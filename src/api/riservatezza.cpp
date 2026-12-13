// K-Zero API - riservatezza delle posizioni dei problemi (vedi riservatezza.hpp).
#include "riservatezza.hpp"

#include <algorithm>
#include <map>
#include <vector>

#include "formato_dati.hpp"
#include "turni.hpp"

namespace kzero::api {

Classe piu_riservata(Classe a, Classe b) { return static_cast<int>(a) >= static_cast<int>(b) ? a : b; }

const char* parametro_per(Classe c) {
    return c == Classe::Particolare ? "--includi-dati-particolari" : "--includi-dati-personali";
}

namespace {

// Schema e versione con cui guardare un file: la versione letta; per un file non letto (errore di forma) l'ultima
// versione che il programma conosce. Nessun valore per un file che non fa parte del formato.
std::optional<std::pair<std::string, int>> schema_di(const std::string& file, const Lettura* lettura) {
    const FileDati* f = file_dati_per_nome(file);
    if (!f) return std::nullopt;
    if (lettura) {
        const auto v = lettura->versioni.find(file);
        if (v != lettura->versioni.end()) return std::make_pair(f->schema, v->second);
    }
    return std::make_pair(f->schema, f->versioni.back());
}

// I primi "pezzi" pezzi di un percorso JSON: ("/persone/2/abilitazioni/1", 2) -> "/persone/2".
std::string prefisso(const std::string& puntatore, std::size_t pezzi) {
    std::size_t fine = 0;
    for (std::size_t i = 0; i < pezzi; ++i) {
        fine = puntatore.find('/', fine + 1);
        if (fine == std::string::npos) return puntatore;
    }
    return puntatore.substr(0, fine);
}

PosizioneMostrata mostra(const kzero::Source& s, const Lettura& l, const Visibilita& v, int profondita) {
    PosizioneMostrata out{s, std::nullopt};
    const auto sv = schema_di(s.file, &l);
    if (!sv) return out;
    const auto livelli = SchemiDati::incorporati().livelli(sv->first, sv->second, s.pointer);
    std::size_t taglio = livelli.size();
    for (std::size_t i = 0; i < livelli.size() && taglio == livelli.size(); ++i)
        if (livelli[i].classe && !visibile(*livelli[i].classe, v)) taglio = i;
    if (taglio == livelli.size()) return out;
    out.ridotta = *livelli[taglio].classe;
    out.posizione = kzero::Source{};
    // Un elemento con tutti i dati personali (es. un'assenza) lascia il posto all'elemento comune a cui appartiene.
    for (std::size_t j = taglio; j < livelli.size(); ++j) {
        if (!livelli[j].titolare) continue;
        const JsonDati& t = *livelli[j].titolare;
        const auto per_file = l.titolari.find(s.file);
        if (per_file == l.titolari.end()) return out;
        const auto codice = per_file->second.find(prefisso(s.pointer, j));
        if (codice == per_file->second.end()) return out;
        const std::string file = t.at("file").get<std::string>();
        const std::string elenco = t.at("elenco").get<std::string>();
        const auto codici = l.codici.find({file, elenco});
        if (codici == l.codici.end()) return out;
        const auto indice = codici->second.find(codice->second);
        if (indice == codici->second.end() || profondita > 4) return out;
        const PosizioneMostrata titolare =
            mostra(kzero::Source{file, "/" + elenco + "/" + std::to_string(indice->second), 0, 0}, l, v, profondita + 1);
        out.posizione = titolare.posizione;
        return out;
    }
    if (taglio > 0) out.posizione = kzero::Source{s.file, prefisso(s.pointer, taglio - 1), 0, 0};
    return out;
}

}  // namespace

Classe classe_della_posizione(const kzero::Source& s, const Lettura& l) {
    const auto sv = schema_di(s.file, &l);
    if (!sv) return Classe::Comune;
    Classe c = Classe::Comune;
    for (const auto& livello : SchemiDati::incorporati().livelli(sv->first, sv->second, s.pointer))
        if (livello.classe) c = piu_riservata(c, *livello.classe);
    return c;
}

PosizioneMostrata mostra_posizione(const kzero::Source& s, const Lettura& l, const Visibilita& v) { return mostra(s, l, v, 0); }

bool file_riservato(const std::string& file) {
    const auto sv = schema_di(file, nullptr);
    if (!sv) return false;
    const auto livelli = SchemiDati::incorporati().livelli(sv->first, sv->second, "");
    return livelli.front().classe && *livelli.front().classe != Classe::Comune;
}

namespace {

// Insiemi disgiunti per le corse legate dai trasbordi.
struct Insiemi {
    std::vector<std::size_t> padre;
    explicit Insiemi(std::size_t n) : padre(n) {
        for (std::size_t i = 0; i < n; ++i) padre[i] = i;
    }
    std::size_t radice(std::size_t x) {
        while (padre[x] != x) x = padre[x] = padre[padre[x]];
        return x;
    }
    void unisci(std::size_t a, std::size_t b) { padre[radice(a)] = radice(b); }
};

}  // namespace

LegameSensibile::LegameSensibile(const kzero::Index* indice) {
    if (!indice) return;
    const kzero::Package& p = indice->package();
    persone_ = !p.transported.empty() || !p.person_cards.empty();
    std::set<kzero::Code> sensibili, porta_a_porta;
    for (const kzero::Place& l : p.places) {
        if (l.sensitive) sensibili.insert(l.code);
        if (l.type == kzero::PlaceType::DoorToDoor) porta_a_porta.insert(l.code);
    }
    const bool tutto_il_porta_a_porta = p.manifest.door_to_door_sensitive;

    // K-027 (D3 dell'arbitro): l'utente dell'elenco con un punto (in tutta la storia, anche le voci sostituite) su una scheda per
    // disabili o individualizzata. Il nome con la scheda direbbe la salute a chi ha i soli dati personali (la scheda dice molto anche
    // senza i particolari: Totali alunni 1, il calendario del committente, una casa porta a porta). Una scheda e' "di salute" se una
    // sua versione ha il tipo disabili (servizio o gruppo) o la casella individualizzato, nella copia o nel suo servizio del
    // pacchetto. Si calcola quando si scrive la cassaforte (chi scrive ha tutti e due i permessi); chi legge senza i particolari non
    // conosce il tipo, ma non decifra nemmeno la sezione dei legati.
    std::set<std::string> schede_di_salute;
    for (const kzero::ServiceCard& sc : p.service_cards) {
        bool salute = false;
        for (const kzero::CardVersion& v : sc.versions) {
            const kzero::Card& k = v.card;
            if (k.chosen && (k.chosen->kind.kind == kzero::ServiceKind::Disability || k.chosen->kind.group == kzero::GroupType::Disabled))
                salute = true;
            if (k.individual && *k.individual) salute = true;
            if (const kzero::Service* s = indice->service(v.service)) {
                if (s->kind.known() && s->kind.value() == kzero::ServiceKind::Disability) salute = true;
                if (s->individual && *s->individual) salute = true;
                for (const kzero::PassengerGroup& g : s->groups)
                    if (g.type.known() && g.type.value() == kzero::GroupType::Disabled) salute = true;
            }
        }
        if (salute) schede_di_salute.insert(sc.id);
    }
    if (!schede_di_salute.empty())
        for (const kzero::ClientList& l : p.client_lists)
            for (const kzero::ListUser& u : l.users)
                for (const kzero::UserPoints& up : u.points)
                    for (const kzero::PointEntry& e : up.history)
                        for (const kzero::PointRule& r : e.rules)
                            if (schede_di_salute.count(r.card_id)) utenti_.insert(u.code);

    // K-033 (P9 e P15 dell'arbitro): la casa di una persona delle schede persona (tutta la storia, anche le voci sostituite) e un suo punto
    // in un luogo privato porta a porta sono sempre legati, anche senza luoghi sensibili e con porta_a_porta_sensibile falso: la persona e' gia'
    // legata (la scheda dice la disabilita'), e la sua casa direbbe dove abita. Prima dell'uscita qui sotto, e con il giro finale: i
    // passeggeri e gli utenti dell'elenco che salgono in quelle case diventano legati anche loro.
    for (const kzero::PersonHome& e : p.person_homes)
        if (e.home && porta_a_porta.count(*e.home)) case_.insert(*e.home);
    for (const kzero::PersonPoint& pt : p.person_points)
        if (porta_a_porta.count(pt.place)) case_.insert(pt.place);
    // K-034 (cambio 10 dell'arbitro): un luogo privato porta a porta usato da un legame (tutta la storia: le voci sostituite e tolte comprese,
    // che non spariscono mai) e' legato come le case e i punti delle persone, per sempre. Cosi' il punto di una persona usato da un legame si
    // puo' togliere (punto-persona --togli) e il suo luogo resta legato. Solo i luoghi privati: una fermata pubblica resta comune.
    const std::set<kzero::Code> porta_a_porta_privati = kzero::private_door_to_door(p);
    // K-038: anche i luoghi della parte B della catena (scheda_b: sale e scende), allo stesso modo.
    for (const kzero::PersonLinks& l : p.person_links)
        for (const kzero::PersonLinkEntry& e : l.history)
            for (const kzero::PersonLinkRule& r : e.rules) {
                for (const kzero::Code& c : {r.board.place, r.alight.place})
                    if (porta_a_porta_privati.count(c)) case_.insert(c);
                if (r.part_b)
                    for (const kzero::Code& c : {r.part_b->board.place, r.part_b->alight.place})
                        if (porta_a_porta_privati.count(c)) case_.insert(c);
            }
    // K-040: un luogo privato porta a porta che e' la partenza o l'arrivo (di tipo luogo) di una versione presente di una scheda utente
    // (ogni versione di ogni scheda, non solo l'ultima) e' legato come le case e i punti delle persone: con il nome della persona direbbe dove
    // va una persona disabile. Prima dell'uscita qui sotto e con il giro finale, come le case del K-033. Solo i luoghi privati porta a porta:
    // un luogo pubblico e un ricovero restano come sono.
    for (const kzero::PersonCard& sc : p.person_cards)
        for (const kzero::PersonCardVersion& v : sc.versions)
            for (const kzero::PersonSide* lato : {&v.content.departure, &v.content.arrival})
                if (lato->kind == kzero::PersonSideKind::Place && porta_a_porta_privati.count(lato->place)) case_.insert(lato->place);
    // K-040: i luoghi ricordati delle schede utente (schede_persona.json versione 7: i lati delle versioni andate e i luoghi dei legami
    // cancellati con la scheda), per sempre, con la stessa condizione. Un codice che non c'e' (piu') in luoghi.json, un luogo pubblico o un
    // ricovero non legano niente.
    for (const kzero::Code& c : p.remembered_places)
        if (porta_a_porta_privati.count(c)) case_.insert(c);

    if (sensibili.empty() && !(tutto_il_porta_a_porta && !porta_a_porta.empty()) && case_.empty()) return;
    const auto sensibile = [&](const kzero::Code& c) { return sensibili.count(c) > 0; };
    const auto casa_pap = [&](const kzero::Code& c) { return porta_a_porta.count(c) > 0; };

    // K-019: gli utenti dell'elenco del committente la cui scuola, o la fermata indicata, sta in un luogo sensibile (la stessa
    // regola dei passeggeri dei gruppi e di chi sale o scende li'). K-020: anche la scuola o la fermata di prima di una modifica a
    // mano (il valore di prima resta nell'elenco: con il nome direbbe la salute a chi ha i soli dati personali).
    for (const kzero::ClientList& l : p.client_lists)
        for (const kzero::ListUser& u : l.users) {
            const auto tocca = [&](const kzero::ListUser& x) {
                bool legato = x.stop && sensibile(x.stop->code);
                if (const kzero::School* sc = indice->school(x.school.code)) legato = legato || sensibile(sc->place.code);
                return legato;
            };
            bool legato = tocca(u);
            for (const kzero::ManualField& m : u.manual)
                if (m.field == kzero::ListField::School || m.field == kzero::ListField::Stop) legato = legato || tocca(*m.before);
            // K-027: un punto (in tutta la storia) in un luogo sensibile o, con tutto il porta a porta sensibile, in una casa porta a
            // porta. Le case legate per altre vie sono sotto, insieme ai passeggeri.
            for (const kzero::UserPoints& up : u.points)
                for (const kzero::PointEntry& e : up.history)
                    for (const kzero::PointRule& r : e.rules)
                        legato = legato || sensibile(r.place.code) || (tutto_il_porta_a_porta && casa_pap(r.place.code));
            if (legato) utenti_.insert(u.code);
        }

    // Gruppi legati e loro passeggeri e case.
    for (const kzero::Service& s : p.services)
        for (const kzero::PassengerGroup& g : s.groups) {
            bool legato = false;
            if (g.school)
                if (const kzero::School* sc = indice->school(g.school->code)) legato = sensibile(sc->place.code);
            for (const auto& f : g.stops) legato = legato || sensibile(f.place.code);
            for (const kzero::Passenger& q : g.passengers) {
                bool lq = legato;
                for (const auto* a : {q.boarding ? &*q.boarding : nullptr, q.alighting ? &*q.alighting : nullptr})
                    if (a) lq = lq || sensibile(a->place.code) || (tutto_il_porta_a_porta && casa_pap(a->place.code));
                if (lq) passeggeri_.insert(q.code);
            }
            if (legato)
                for (const auto& f : g.stops)
                    if (casa_pap(f.place.code)) case_.insert(f.place.code);
        }
    if (tutto_il_porta_a_porta) case_.insert(porta_a_porta.begin(), porta_a_porta.end());

    // Corse: insieme alle corse legate dai trasbordi, quelle che passano da un luogo sensibile legano le case che toccano.
    Insiemi insiemi(p.trips.size());
    std::map<kzero::Code, std::size_t> trasbordo;
    for (std::size_t i = 0; i < p.trips.size(); ++i)
        for (const kzero::Passage& ps : p.trips[i].passages)
            for (const auto& h : ps.transfers) {
                const auto [it, nuovo] = trasbordo.emplace(h.code, i);
                if (!nuovo) insiemi.unisci(i, it->second);
            }
    std::set<std::size_t> radici_sensibili;
    for (std::size_t i = 0; i < p.trips.size(); ++i)
        for (const kzero::Passage& ps : p.trips[i].passages)
            if (sensibile(ps.place.code)) radici_sensibili.insert(insiemi.radice(i));
    for (std::size_t i = 0; i < p.trips.size(); ++i)
        if (radici_sensibili.count(insiemi.radice(i)))
            for (const kzero::Passage& ps : p.trips[i].passages)
                if (casa_pap(ps.place.code)) case_.insert(ps.place.code);

    // K-012: i committenti privati con un servizio legato (la regola in riservatezza.hpp). Un servizio e' legato se i suoi
    // gruppi, le loro fermate o i loro passeggeri toccano un luogo sensibile (o, con tutto il porta a porta sensibile, una casa
    // porta a porta), oppure se una sua corsa passa da un luogo sensibile, da sola o con i trasbordi (o da una casa porta a
    // porta, con tutto il porta a porta sensibile).
    std::set<kzero::Code> servizi_legati;
    for (const kzero::Service& s : p.services) {
        bool legato = false;
        const auto tocca = [&](const kzero::Code& luogo) {
            legato = legato || sensibile(luogo) || (tutto_il_porta_a_porta && casa_pap(luogo));
        };
        for (const kzero::PassengerGroup& g : s.groups) {
            if (g.school)
                if (const kzero::School* sc = indice->school(g.school->code)) tocca(sc->place.code);
            for (const auto& f : g.stops) tocca(f.place.code);
            for (const kzero::Passenger& q : g.passengers)
                for (const auto* a : {q.boarding ? &*q.boarding : nullptr, q.alighting ? &*q.alighting : nullptr})
                    if (a) tocca(a->place.code);
        }
        if (legato) servizi_legati.insert(s.code);
    }
    for (std::size_t i = 0; i < p.trips.size(); ++i) {
        bool legata = radici_sensibili.count(insiemi.radice(i)) > 0;
        if (tutto_il_porta_a_porta)
            for (const kzero::Passage& ps : p.trips[i].passages) legata = legata || casa_pap(ps.place.code);
        if (legata)
            for (const kzero::Ref& r : p.trips[i].services) servizi_legati.insert(r.code);
    }
    std::set<kzero::Code> privati;
    for (const kzero::Client& c : p.clients)
        if (c.is_private) privati.insert(c.code);
    if (!privati.empty())
        for (const kzero::Service& s : p.services) {
            if (!servizi_legati.count(s.code)) continue;
            const kzero::Contract* ct = indice->contract(s.contract.code);
            if (ct && privati.count(ct->client.code)) committenti_.insert(ct->client.code);
        }

    // Passeggeri e case si legano a vicenda, fino a quando non cambia piu' nulla; dal K-027 anche gli utenti dell'elenco e le case dei
    // loro punti (un utente legato lega la casa porta a porta dove sale; una casa legata lega l'utente che ci sale).
    for (bool cambiato = true; cambiato;) {
        cambiato = false;
        for (const kzero::ClientList& l : p.client_lists)
            for (const kzero::ListUser& u : l.users)
                for (const kzero::UserPoints& up : u.points)
                    for (const kzero::PointEntry& e : up.history)
                        for (const kzero::PointRule& r : e.rules) {
                            if (!casa_pap(r.place.code)) continue;
                            const bool lu = utenti_.count(u.code) > 0, lc = case_.count(r.place.code) > 0;
                            if (lu && !lc) cambiato = case_.insert(r.place.code).second || cambiato;
                            if (lc && !lu) cambiato = utenti_.insert(u.code).second || cambiato;
                        }
        for (const kzero::Service& s : p.services)
            for (const kzero::PassengerGroup& g : s.groups)
                for (const kzero::Passenger& q : g.passengers)
                    for (const auto* a : {q.boarding ? &*q.boarding : nullptr, q.alighting ? &*q.alighting : nullptr}) {
                        if (!a || !casa_pap(a->place.code)) continue;
                        const bool lq = passeggeri_.count(q.code) > 0, lc = case_.count(a->place.code) > 0;
                        if (lq && !lc) cambiato = case_.insert(a->place.code).second || cambiato;
                        if (lc && !lq) cambiato = passeggeri_.insert(q.code).second || cambiato;
                    }
    }
}

bool LegameSensibile::legato(const std::string& tipo, const kzero::Code& codice) const {
    if (tipo == "passeggero") return passeggero(codice);
    if (tipo == "casa") return casa(codice);
    if (tipo == "committente") return committente(codice);
    if (tipo == "utente") return utente(codice);
    if (tipo == "persona") return persone_;   // K-031 (D3): ogni persona delle schede persona, e ogni sua scheda
    return false;
}

std::string trasportato(const kzero::Source& elemento, const Lettura& lettura) {
    const auto sv = schema_di(elemento.file, &lettura);
    if (!sv) return {};
    const auto livelli = SchemiDati::incorporati().livelli(sv->first, sv->second, elemento.pointer);
    const auto& ultimo = livelli.back();
    return ultimo.previsto && ultimo.trasportato && ultimo.trasportato->is_string() ? ultimo.trasportato->get<std::string>()
                                                                                   : std::string();
}

bool in_trasportato(const kzero::Source& posizione, const Lettura& lettura) {
    const auto sv = schema_di(posizione.file, &lettura);
    if (!sv) return false;
    for (const auto& l : SchemiDati::incorporati().livelli(sv->first, sv->second, posizione.pointer))
        if (l.previsto && l.trasportato) return true;
    return false;
}

bool motivo_dei_turni_riservato(const kzero::Package& pacchetto, const Visibilita& visibilita) {
    return !visibile(Classe::Particolare, visibilita) && kzero::kind_requirements(pacchetto).any();
}

std::vector<kzero::Problem> turni_senza_motivo(std::vector<kzero::Problem> problemi, const kzero::Package& pacchetto,
                                               bool non_verificato) {
    std::map<kzero::Code, const kzero::Source*> persone, mezzi;
    for (const kzero::Person& x : pacchetto.persons) persone.emplace(x.code, &x.src);
    for (const kzero::Vehicle& x : pacchetto.vehicles) mezzi.emplace(x.code, &x.src);
    for (kzero::Problem& x : problemi) {
        const bool persona = x.check == kzero::Check::RecurringShiftPersonFact;
        if (!persona && x.check != kzero::Check::RecurringShiftVehicleFact) continue;
        const char* chi = persona ? "persona" : "mezzo";
        std::vector<kzero::Param> tenuti;
        const kzero::Source* dove = nullptr;
        for (const kzero::Param& p : x.params) {
            if (p.name != "turno" && p.name != chi && p.kind != kzero::Param::Kind::Days) continue;
            if (p.name == chi) {
                const auto& elenco = persona ? persone : mezzi;
                const auto it = elenco.find(p.text);
                if (it != elenco.end()) dove = it->second;
            }
            tenuti.push_back(p);
        }
        x.variant = persona ? (non_verificato ? kScopertoMotivoNonVerificato : kScopertoSenzaMotivo)
                            : (non_verificato ? kSenzaMezzoMotivoNonVerificato : kSenzaMezzoSenzaMotivo);
        x.params = std::move(tenuti);
        x.where = dove ? *dove : kzero::Source{};   // la persona o il mezzo ci sono sempre: il piano li ha trovati
    }
    return kzero::group_by_days(std::move(problemi));
}

}  // namespace kzero::api
