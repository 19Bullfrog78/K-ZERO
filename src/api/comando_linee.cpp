// K-Zero API - le linee (K-045): kzero nuova-linea, nuova-corsa-linea, cambia-corsa-linea, correggi-corsa-linea, correggi-linea, fine-linee,
// togli-linea, togli-corsa-linea e lotto-linee (scrivono linee.json e gli elementi che ne nascono; uscita "linea") e kzero linee (l'elenco,
// legge soltanto; uscita "elenco_linee").
//
// Le regole stanno nel nucleo (linee.hpp). Come i comandi delle schede della ditta: solo un pacchetto chiuso, i permessi dei dati personali e
// particolari, i valori sull'ingresso standard, --riferimento e --data obbligatori, anteprima senza --scrivi. In piu':
// - i giorni prima della data di un cambio non cambiano mai; niente si corregge, si taglia o si sposta da solo; i turni non cambiano da soli:
//   l'uscita dice cosa aggiungere e dove;
// - prima di scrivere si confrontano gli errori di kzero controlla prima e dopo: "correggi" e "togli" con un errore nuovo nei dati si fermano;
//   gli altri lo dicono. Gli errori del piano (gli orari di lavoro) si dicono sempre e non fermano mai: l'orario lo decide il committente;
// - i problemi si mostrano con la regola di kzero controlla (problemi_mostrati.hpp) e le opzioni del comando; quelli di un rifiuto con --scrivi solo
//   con i codici, anche con le opzioni (problemi_di_un_rifiuto), perche' non lascia nessuna voce nel registro degli accessi; in anteprima, dove la
//   voce c'e', con le opzioni (K-046);
// - una regola sola per ridare una fine tagliata (ridai_la_fine).
#include <algorithm>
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
#include "elenco.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "linee.hpp"
#include "linee_scrittura.hpp"
#include "problemi_mostrati.hpp"
#include "righe_campi.hpp"
#include "schede_scrittura.hpp"
#include "turni.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
using kzero::Code;
using kzero::Day;
using kzero::DateRange;
using kzero::LineRegister;
using kzero::LineTrip;
using kzero::LineTripVersion;
using kzero::ServiceLine;

constexpr std::size_t kRigheLinee = 200;   // P8: una linea lunga non sta nelle 64 righe degli altri comandi
const char* kGiorni[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};

std::string data(Day d) { return kzero::text_from_day(d); }
Day segno_data(const Parametri& p) { return p.data_sblocco ? *p.data_sblocco : 0; }   // --data: "oggi", scritta dall'utente (il programma non usa l'orologio)
std::string ora_testo(kzero::Minutes m) { return kzero::text_from_minutes(m); }
std::string periodo(DateRange r) { return "dal " + data(r.from) + " al " + data(r.to); }
std::string elenco_di(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
std::string giorni_testo(const kzero::Weekdays& w) {
    std::vector<std::string> v;
    for (int i = 0; i < 7; ++i)
        if (w.has(static_cast<kzero::Weekday>(i))) v.push_back(kGiorni[i]);
    return v.size() == 7 ? "tutti i giorni" : elenco_di(v);
}
std::string km_scritti(double v) {
    std::string t = std::to_string(kzero::righe::tre_decimali(v));
    while (t.back() == '0') t.pop_back();
    if (t.back() == '.') t.pop_back();
    std::replace(t.begin(), t.end(), '.', ',');
    return t;
}
std::string km_testo(const kzero::LineKm& k) {
    switch (k.from) {
        case kzero::LineKm::From::Total: return km_scritti(k.km);
        case kzero::LineKm::From::Rows: return km_scritti(k.km) + " (somma delle righe, totale non scritto)";
        case kzero::LineKm::From::NotWritten: break;
    }
    return "non scritti";
}
std::string cosa_testo(std::vector<std::string> v) {
    for (std::string& x : v) std::replace(x.begin(), x.end(), '_', ' ');
    return elenco_di(v);
}

[[noreturn]] void non_ammessa(const std::string& m) { throw ErroreKZero(Errore::LineaNonAmmessa, "Linee non scritte: " + m + ". Niente e' cambiato."); }
[[noreturn]] void non_trovata(const std::string& m) { throw ErroreKZero(Errore::LineaNonTrovata, m + " (kzero linee le elenca). Niente e' cambiato."); }

// --- I rifiuti dell'ingresso e del contenuto ------------------------------------------------------------------------------------------

[[noreturn]] void errore_righe(const kzero::LineInput& x) {
    std::string m;
    switch (x.fault) {
        case kzero::LineInputFault::UnknownField: m = "\"" + x.field + "\" non e' tra i valori che questo comando legge"; break;
        case kzero::LineInputFault::RepeatedField: m = "\"" + x.field + "\" e' scritto due volte"; break;
        case kzero::LineInputFault::BadValue: m = "il valore di \"" + x.field + "\" e' scritto male (docs/formato-dati.md, \"I comandi delle linee\")"; break;
        case kzero::LineInputFault::StopsAndEdits:
            m = "le fermate intere (\"fermata: ...\") non vanno insieme alle modifiche a pezzi (togli, aggiungi, sposta, orario...)";
            break;
        case kzero::LineInputFault::None: break;
    }
    throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(x.line) + ": " + m + ". Niente e' cambiato.");
}

std::string pezzi_testo(const kzero::LinePartsResolved& p) {
    const std::string dove = p.place.empty() ? "" : " (" + p.place + ")";
    switch (p.fault) {
        case kzero::LinePartFault::OneSided: return "la linea " + p.place + " ha solo uno tra \"da\" e \"a\": servono tutti e due, o nessuno";
        case kzero::LinePartFault::Missing: return "con piu' linee ognuna vuole il suo pezzo: manca quello di " + p.place + " (\"linea: " + p.place + " / da ... / a ...\")";
        case kzero::LinePartFault::PlaceNotOnTrip: return "un pezzo comincia o finisce dove la corsa non passa" + dove;
        case kzero::LinePartFault::NeedsOccurrence: return "la corsa passa piu' volte da " + p.place + ": nel pezzo serve la volta (es. " + p.place + "/2)";
        case kzero::LinePartFault::AtTransit: return "un pezzo comincia o finisce in un transito" + dove + ": i confini sono fermate";
        case kzero::LinePartFault::Reversed: return "il pezzo della linea " + p.place + " finisce prima di cominciare (o nella stessa fermata)";
        case kzero::LinePartFault::Overlap: return "due pezzi hanno lo stesso tratto (quello che parte da " + p.place + "): i suoi km sarebbero contati due volte";
        case kzero::LinePartFault::Gap: return "il tratto che parte da " + p.place + " non e' nel pezzo di nessuna linea: i suoi km sarebbero persi";
        case kzero::LinePartFault::LineTwice: return "la linea " + p.place + " c'e' due volte nella stessa corsa";
        case kzero::LinePartFault::None: break;
    }
    return "i pezzi non tornano";
}

std::string contenuto_testo(const kzero::LineContent& c, const std::vector<kzero::LineStop>& fermate) {
    std::string riga;
    if (c.stop >= 0 && static_cast<std::size_t>(c.stop) < fermate.size())
        riga = " (fermata " + std::to_string(c.stop + 1) + ", " + ora_testo(fermate[static_cast<std::size_t>(c.stop)].time) + " " +
               fermate[static_cast<std::size_t>(c.stop)].place + ")";
    using F = kzero::LineContentFault;
    switch (c.fault) {
        case F::PeriodReversed: return "il periodo finisce prima di cominciare";
        case F::TooFewStops: return "servono almeno due fermate";
        case F::TimeBackwards: return "l'orario torna indietro" + riga;
        case F::DepartureBefore: return "la partenza e' prima dell'arrivo" + riga;
        case F::TransitAtEnds: return "la prima e l'ultima fermata non possono essere un transito" + riga;
        case F::TransitDeparture: return "un transito non ha la partenza: il mezzo passa senza fermarsi" + riga;
        case F::SamePlaceTwice: return "due righe di fila nello stesso luogo" + riga + ": se il mezzo aspetta si scrive la partenza (\"parte HH:MM\")";
        case F::KmOnFirstStop:
            return "i km di una fermata sono quelli dalla fermata prima: la prima non ne ha" + riga + ". Se prima c'era un'altra fermata, togliere i "
                   "suoi km (\"km: LUOGO pieni -\")";
        case F::PlaceUnknown: return "il luogo '" + c.detail + "' non c'e' nel pacchetto (luoghi.json; le fermate nuove si scrivono li')";
        case F::PlacePrivate: return "il luogo '" + c.detail + "' e' privato: una linea ferma solo in luoghi pubblici";
        case F::BaseUnknown: return "il calendario di base '" + c.detail + "' non c'e' nel pacchetto (calendari.json)";
        case F::BaseFromLines:
            return "il calendario di base '" + c.detail + "' e' fatto dal registro delle linee, o ci arriva attraverso altri calendari: serve un calendario "
                   "scritto a parte (es. i giorni feriali)";
        case F::NoWeekdays: return "nessun giorno della settimana";
        case F::LineUnknown: return "la linea '" + c.detail + "' non c'e' nel registro (kzero linee)";
        case F::Parts: return pezzi_testo(c.parts);
        case F::DifferentCompanies: return "le linee della corsa sono di contratti di aziende diverse: un viaggio e' di una azienda sola";
        case F::ConnectionNotOnTrip: return "una coincidenza e' a '" + c.detail + "', dove la corsa non passa";
        case F::ConnectionWait: return "la corsa parte da " + c.detail + " prima dell'arrivo della coincidenza da aspettare";
        case F::ConnectionGuarantee: return "la corsa arriva a " + c.detail + " dopo la partenza della coincidenza da garantire";
        case F::None: break;
    }
    return "la corsa non torna";
}

[[noreturn]] void rifiuto(const kzero::LineApply& a) {
    const std::string riga = a.line > 0 ? " (riga " + std::to_string(a.line) + " dell'ingresso)" : "";
    using R = kzero::LineApply::Refusal;
    switch (a.refusal) {
        case R::MissingField: non_ammessa("per la corsa serve anche \"" + a.detail + ": ...\"");
        case R::StopRefUnknown: non_ammessa("la fermata '" + a.detail + "' non c'e' nella corsa" + riga);
        case R::StopRefAmbiguous: non_ammessa("la corsa passa piu' volte da '" + a.detail + "': scrivere la volta (es. " + a.detail + "/2)" + riga);
        case R::StopEditConflict: non_ammessa("due righe sulla stessa fermata si contraddicono ('" + a.detail + "')" + riga);
        case R::PartStopRemoved:
            non_ammessa("la fermata " + a.detail + " era il confine tra i pezzi di due linee e non c'e' piu': scrivere i pezzi nuovi (\"linea: LN-... / da ... / "
                        "a ...\", una riga per linea)");
        case R::PartsNeeded:
            non_ammessa("le fermate sono riscritte tutte e la corsa fa piu' linee: scrivere anche i pezzi (\"linea: LN-... / da ... / a ...\", una riga per "
                        "linea)");
        case R::Content: non_ammessa(contenuto_testo(a.content, a.stops));
        case R::None: break;
    }
    non_ammessa("la corsa non torna");
}

// --- Il calcolo --------------------------------------------------------------------------------------------------------------------------

enum class Azione { NuovaLinea, NuovaCorsa, Cambia, CorreggiVersione, CorreggiCorsa, CorreggiLinea, Fine, FineAnnullata, TogliLinea, TogliVersione, TogliCorsa, Lotto, LottoTolto };
const char* nome_azione(Azione a) {
    switch (a) {
        case Azione::NuovaLinea: return "linea_nuova";
        case Azione::NuovaCorsa: return "corsa_nuova";
        case Azione::Cambia: return "corsa_cambiata";
        case Azione::CorreggiVersione: return "versione_corretta";
        case Azione::CorreggiCorsa: return "corsa_corretta";
        case Azione::CorreggiLinea: return "linea_corretta";
        case Azione::Fine: return "fine_scritta";
        case Azione::FineAnnullata: return "fine_annullata";
        case Azione::TogliLinea: return "linea_tolta";
        case Azione::TogliVersione: return "versione_tolta";
        case Azione::TogliCorsa: return "corsa_tolta";
        case Azione::Lotto: return "lotto_scritto";
        case Azione::LottoTolto: return "lotto_tolto";
    }
    return "?";
}

struct Giornate {   // dei giorni di servizio: quanti, il primo e l'ultimo, e i periodi (interrotti dai giorni di servizio che non c'entrano)
    int quante = 0;
    std::vector<DateRange> periodi;
};
struct VersioneToccata {
    Code corsa;             // CL-000001
    int numero = 0;
    const char* stato = "";
    std::optional<DateRange> prima, dopo;
    Code elemento;          // la corsa in corse.json
};
struct DaVedere { std::string cosa, elemento, corsa, corsa_nuova, dove, messaggio; };   // un turno, un blocco, un'assegnazione, un modo

struct Uscita {
    Azione azione = Azione::NuovaLinea;
    std::string titolo;                      // la prima riga del testo
    std::vector<Code> linee;
    Code corsa, lotto;
    int versione = 0;
    std::vector<std::string> cosa;
    std::vector<VersioneToccata> versioni;
    Giornate tolte;                          // giornate in cui la corsa girava e adesso no
    Giornate passate;                        // giornate prima di --data che cambiano
    std::vector<DaVedere> da_vedere;
    std::vector<std::string> informazioni;
    // I problemi com'escono dal nucleo, senza nessun testo: li scrivono solo uscita() e problemi_di_un_rifiuto(), ognuno con la sua regola.
    std::vector<kzero::Problem> errori;      // gli errori nuovi
    std::vector<kzero::Problem> avvisi;      // i controlli del registro su quello che e' stato toccato
    // Anche un errore riservato ferma la giornata: cambia solo quello che si legge.
    std::vector<kzero::Problem> errori_nei_dati() const {
        std::vector<kzero::Problem> v;
        for (const kzero::Problem& p : errori)
            if (!definizione_controllo(p.check).piano) v.push_back(p);
        return v;
    }
    bool giornata_ferma() const { return !errori_nei_dati().empty(); }
};
struct Calcolo {
    Lettura vecchia, nuova;
    Uscita u;
    std::string nota;
};

ServiceLine& linea_di(LineRegister& r, const Code& c) {
    for (ServiceLine& l : r.lines)
        if (l.code == c) return l;
    non_trovata("La linea '" + c + "' non c'e' nel registro");
}
LineTrip& corsa_di(LineRegister& r, const Code& c) {
    for (LineTrip& t : r.trips)
        if (t.code == c) return t;
    non_trovata("La corsa di linea '" + c + "' non c'e' nel registro");
}
LineTripVersion* versione_di(LineTrip& t, int n) {
    for (LineTripVersion& v : t.versions)
        if (v.number == n) return &v;
    return nullptr;
}
std::string nome_versione(const Code& corsa, const LineTripVersion& v) {
    return "la versione " + std::to_string(v.number) + " della corsa " + corsa + " (" + periodo(v.valid) + ")";
}
// Il numero di una versione nuova: mai uno gia' dato, nemmeno di una tolta.
int numero_nuovo(const LineRegister& r, const LineTrip& t) {
    int n = 0;
    for (const LineTripVersion& v : t.versions) n = std::max(n, v.number);
    for (const kzero::RemovedLine& x : r.removed)
        if (x.code == t.code)
            for (int k : x.versions) n = std::max(n, k);
    return n + 1;
}
bool ha_versioni(const LineRegister& r, const Code& linea) {
    return std::any_of(r.trips.begin(), r.trips.end(), [&](const LineTrip& t) {
        return std::any_of(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& v) { return v.does(linea); });
    });
}

// Il primo giorno in cui finisce una delle linee della versione (vuoto: nessuna ha una fine). Per una versione tagliata e' il giorno della fine che
// l'ha tagliata: la versione finisce il giorno prima, e nessuna sua linea puo' finire prima di cosi'.
std::optional<Day> prima_fine(const LineRegister& r, const LineTripVersion& v) {
    std::optional<Day> x;
    for (const kzero::LinePart& p : v.lines)
        if (const ServiceLine* l = r.line(p.line.code); l && l->end && (!x || l->end->from < *x)) x = l->end->from;
    return x;
}
// UNA REGOLA per la traccia di una fine tagliata (al_prima_della_fine): vale solo insieme alla linea la cui fine l'ha messa. era: prima_fine della
// versione prima del cambio. Se adesso e' un altro giorno, o nessuno, la traccia se ne va, anche quella che la versione dopo ridarebbe a questa.
void traccia_con_la_sua_linea(const LineRegister& r, LineTrip& t, LineTripVersion& v, std::optional<Day> era) {
    if (prima_fine(r, v) == era) return;
    v.before_line_end.reset();
    for (LineTripVersion& w : t.versions)
        if (w.shortens && w.shortens->version == v.number) w.shortens->before_line_end.reset();
}

// UNA REGOLA per ridare una fine tagliata (togliendo una versione, o annullando la fine di una linea): mai oltre la fine di una sua linea, mai
// sopra un'altra versione. Che la fine sia ancora quella messa dal comando lo guarda chi chiama, che sa quale comando era.
void ridai_la_fine(const LineRegister& r, const LineTrip& t, LineTripVersion& v, Day fine) {
    for (const kzero::LinePart& p : v.lines)
        if (const ServiceLine* l = r.line(p.line.code); l && l->end && fine >= l->end->from)
            non_ammessa(nome_versione(t.code, v) + " dovrebbe riprendere la sua fine (" + data(fine) + "), ma la linea " + l->code + " finisce il " +
                        data(l->end->from) + ": prima annullare la fine (kzero fine-linee --togli)");
    for (const LineTripVersion& w : t.versions)
        if (w.number != v.number && w.valid.from <= fine && w.valid.to >= v.valid.from)
            non_ammessa(nome_versione(t.code, v) + " dovrebbe riprendere la sua fine (" + data(fine) + "), ma andrebbe sopra " + nome_versione(t.code, w) +
                        ": prima togliere o correggere quella");
    v.valid.to = fine;
}

// Toglie una versione. Quella che aveva accorciato riprende la sua fine, e la traccia della fine di una linea (se c'era) torna a lei.
// tolte: tutte quelle che se ne vanno con questo comando (a loro non si rida' niente).
void togli_versione(LineRegister& r, LineTrip& t, int numero, const std::vector<int>& tolte) {
    const auto it = std::find_if(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& v) { return v.number == numero; });
    const LineTripVersion via = *it;
    t.versions.erase(it);
    if (!via.shortens) return;
    LineTripVersion* p = versione_di(t, via.shortens->version);
    if (!p || std::find(tolte.begin(), tolte.end(), p->number) != tolte.end()) return;
    if (p->valid.to != via.shortens->end)
        non_ammessa("la versione " + std::to_string(p->number) + " della corsa " + t.code + " finiva il " + data(via.shortens->end) + " per far posto alla versione " +
                    std::to_string(numero) + ", ma adesso finisce il " + data(p->valid.to) + ": la sua fine e' stata cambiata dopo, e il programma non sa quale "
                    "ridarle. Prima rimetterla con kzero correggi-corsa-linea");
    ridai_la_fine(r, t, *p, via.shortens->previous_end);
    p->before_line_end = via.shortens->before_line_end;
}

// Il lotto di una linea: nel registro, o copiato da un gruppo di servizi scritto a mano (stesso codice). Mai creato da solo: un codice scritto
// male non fa un lotto nuovo.
void lotto_della_linea(LineRegister& r, const kzero::Package& p, const Lettura& l, const Code& lotto, const Code& contratto, const kzero::LineMark& segno,
                       Uscita& u) {
    const kzero::LineLot* x = r.lot(lotto);
    if (!x) {
        const kzero::ServiceLot* g = nullptr;
        for (const kzero::ServiceLot& y : p.lots)
            if (y.code == lotto) g = &y;
        if (!g)
            non_ammessa("il lotto '" + lotto + "' non c'e', ne' nel registro ne' in gruppi_servizi.json: se e' nuovo si crea con kzero lotto-linee --lotto " + lotto);
        kzero::LineLot nuovo{g->code, g->name, kzero::Ref{g->contract.code, {}}, {}, segno, {}, {}};
        for (const JsonDati& y : l.documenti.at("gruppi_servizi.json").at("gruppi_servizi"))
            if (y.at("codice") == lotto && y.contains("nota")) nuovo.note = y.at("nota").get<std::string>();
        r.lots.push_back(nuovo);
        u.informazioni.push_back("Il lotto " + lotto + " c'era gia' in gruppi_servizi.json: copiato nel registro (nome, contratto e nota); i suoi servizi che non "
                                 "sono linee non cambiano.");
        x = &r.lots.back();
    }
    if (x->contract.code != contratto)
        non_ammessa("il lotto " + lotto + " e' del contratto " + x->contract.code + ", la linea e' del contratto " + contratto + ": lotto e linea hanno lo stesso "
                    "contratto");
}

// --- Cosa cambia, giorno per giorno --------------------------------------------------------------------------------------------------------

// Quello che la corsa fa un giorno (le linee, le fermate, i km, le coincidenze...), senza codici, numeri e date.
std::string impronta(const LineRegister& r, const LineTrip& t, const LineTripVersion& v) {
    LineRegister uno;
    LineTrip c = t;
    c.name = "x";
    c.external.clear();
    LineTripVersion w = v;
    w.trip = w.calendar = "x";
    c.versions = {w};
    uno.trips = {c};
    for (const kzero::LinePart& p : v.lines)   // con le linee scritte per codice, non per servizio
        if (const ServiceLine* l = r.line(p.line.code)) {
            ServiceLine x = *l;
            x.service = l->code;
            uno.lines.push_back(x);
        }
    JsonDati j = linee::elementi(uno).corse.front().second;
    if (v.total_loaded_km) j["totale_pieni"] = *v.total_loaded_km;
    if (v.total_empty_km) j["totale_vuoti"] = *v.total_empty_km;
    return j.dump();
}

struct GiorniDi {   // una corsa prima e dopo
    const LineTrip* prima = nullptr;
    const LineTrip* dopo = nullptr;
};
void aggiungi_giorno(Giornate& g, Day d, bool di_fila) {
    ++g.quante;
    if (di_fila && !g.periodi.empty()) g.periodi.back().to = d;
    else g.periodi.push_back({d, d});
}

void giorno_per_giorno(const LineRegister& a, const LineRegister& b, const kzero::Index& ia, const kzero::Index& ib, Day data_del_comando, Uscita& u) {
    std::map<Code, GiorniDi> corse;
    for (const LineTrip& t : a.trips) corse[t.code].prima = &t;
    for (const LineTrip& t : b.trips) corse[t.code].dopo = &t;
    std::set<Day> tolte, passate, restano;
    for (const auto& [codice, c] : corse) {
        struct V {
            const LineTripVersion* v;
            kzero::Calendar cal;
            std::string cosa;
        };
        const auto versioni = [](const LineRegister& r, const LineTrip* t) {
            std::vector<V> x;
            if (t)
                for (const LineTripVersion& v : t->versions) x.push_back({&v, kzero::line_version_calendar(v), impronta(r, *t, v)});
            return x;
        };
        const std::vector<V> pa = versioni(a, c.prima), pb = versioni(b, c.dopo);
        const auto uguali = [&] {
            if (pa.size() != pb.size()) return false;
            for (std::size_t i = 0; i < pa.size(); ++i) {
                bool c_e = false;
                for (const V& y : pb)
                    c_e = c_e || (y.v->number == pa[i].v->number && y.v->valid.from == pa[i].v->valid.from && y.v->valid.to == pa[i].v->valid.to &&
                                  y.v->base == pa[i].v->base && giorni_testo(y.v->days) == giorni_testo(pa[i].v->days) && y.cosa == pa[i].cosa);
                if (!c_e) return false;
            }
            return true;
        };
        if (uguali()) continue;
        std::optional<DateRange> tutto;
        for (const auto* x : {&pa, &pb})
            for (const V& y : *x) tutto = tutto ? DateRange{std::min(tutto->from, y.v->valid.from), std::max(tutto->to, y.v->valid.to)} : y.v->valid;
        if (!tutto) continue;
        const auto quel_giorno = [](const std::vector<V>& x, Day d, const kzero::Index& idx) -> const V* {
            for (const V& y : x)
                if (y.v->valid.from <= d && d <= y.v->valid.to) return kzero::calendar_active(y.cal, d, idx) ? &y : nullptr;
            return nullptr;
        };
        for (Day d = tutto->from; d <= tutto->to; ++d) {
            const V* x = quel_giorno(pa, d, ia);
            const V* y = quel_giorno(pb, d, ib);
            if (x && !y) tolte.insert(d);
            if (y) restano.insert(d);
            if (d < data_del_comando && (static_cast<bool>(x) != static_cast<bool>(y) || (x && x->cosa != y->cosa))) passate.insert(d);
        }
    }
    Day precedente = 0;
    for (Day d : tolte) {   // un periodo si interrompe solo dove la corsa gira ancora
        const auto n = restano.lower_bound(precedente);
        aggiungi_giorno(u.tolte, d, u.tolte.quante > 0 && !(n != restano.end() && *n < d));
        precedente = d;
    }
    for (Day d : passate) aggiungi_giorno(u.passate, d, true);
}

// --- Chi usa la corsa: turni, blocchi, assegnazioni, modi. Il programma non li cambia: dice cosa fare. ---------------------------------------

std::optional<kzero::Minutes> comincia(const kzero::ShiftItem& i, const kzero::Package& p) {
    if (!i.is_trip) return i.activity.start;
    for (const kzero::Trip& t : p.trips)
        if (t.code == i.trip.trip.code) {
            const kzero::PartResolution r = kzero::resolve_part(i.trip, t);
            if (r.problem == kzero::PartProblem::None && !t.passages.empty()) return t.passages[r.from].time;
        }
    return std::nullopt;
}

// Il passaggio dove comincia un pezzo della corsa vecchia, nella versione nuova. Certo solo se le fermate sono gli stessi luoghi nello stesso ordine
// (cambiano gli orari), o se il luogo c'e' una volta sola prima e dopo; se no vuoto: in un anello la stessa volta puo' essere un altro passaggio.
const kzero::LineStop* stesso_passaggio(const kzero::Trip* vecchia, const kzero::ShiftTrip& pezzo, const LineTripVersion& nuova) {
    if (!pezzo.from) return &nuova.stops.front();   // il pezzo comincia con la corsa
    if (!vecchia) return nullptr;
    const kzero::PartResolution p = kzero::resolve_part(pezzo, *vecchia);
    if (p.problem != kzero::PartProblem::None) return nullptr;
    if (std::equal(vecchia->passages.begin(), vecchia->passages.end(), nuova.stops.begin(), nuova.stops.end(),
                   [](const kzero::Passage& a, const kzero::LineStop& b) { return a.place.code == b.place; }))
        return &nuova.stops[p.from];
    const Code& luogo = pezzo.from->place.code;
    const auto prima = std::count_if(vecchia->passages.begin(), vecchia->passages.end(), [&](const kzero::Passage& a) { return a.place.code == luogo; });
    const auto qui = [&](const kzero::LineStop& b) { return b.place == luogo; };
    if (prima != 1 || std::count_if(nuova.stops.begin(), nuova.stops.end(), qui) != 1) return nullptr;
    return &*std::find_if(nuova.stops.begin(), nuova.stops.end(), qui);
}

// vecchia: la corsa (corse.json) che c'era; nuova: quella che la segue (vuota: nessuna), con le sue fermate; giorni: quelli in cui la vecchia non
// gira piu' (o, per una correzione, cambia).
void chi_la_usa(const kzero::Package& p, const Code& vecchia, const LineTripVersion* nuova, DateRange giorni, bool corretta, Uscita& u) {
    const kzero::Trip* corsa = nullptr;
    for (const kzero::Trip& t : p.trips)
        if (t.code == vecchia) corsa = &t;
    for (const kzero::Shift& s : p.shifts)
        for (std::size_t i = 0; i < s.items.size(); ++i) {
            const kzero::ShiftItem& it = s.items[i];
            if (!it.is_trip || it.trip.trip.code != vecchia) continue;
            DaVedere x{"turno", s.code, vecchia, nuova && !corretta ? nuova->trip : Code(), "", ""};
            const bool a_pezzi = it.trip.from || it.trip.to;
            const std::optional<kzero::Minutes> prima = comincia(it, p);
            if (corretta) {
                x.messaggio = "nel turno " + s.code + " c'e' la corsa " + vecchia + ": da adesso vale il suo contenuto nuovo";
            } else if (const kzero::LineStop* f = nuova ? stesso_passaggio(corsa, it.trip, *nuova) : nullptr; nuova && !f) {
                x.messaggio = "nel turno " + s.code + " aggiungi la corsa " + nuova->trip + ", senza togliere " + vecchia + ": serve ai giorni prima del " + data(giorni.from) +
                              ". Il posto e' da guardare: il passaggio da " + it.trip.from->place.code + ", dove comincia il pezzo, nella corsa nuova non si riconosce con certezza";
            } else if (nuova) {
                const kzero::Minutes ora = f->time;
                x.dove = prima && ora < *prima ? "prima" : "dopo";
                x.messaggio = "nel turno " + s.code + " aggiungi la corsa " + nuova->trip + " (" + ora_testo(ora) + ") " + x.dove + (x.dove == "prima" ? " della" : " la") +
                              " corsa " + vecchia + (prima ? " (" + ora_testo(*prima) + ")" : std::string()) + ", senza togliere " + vecchia +
                              ": serve ai giorni prima del " + data(giorni.from);
                // Gli elementi del turno vanno in ordine di orario (K-CTR-055), anche quelli che non ci sono lo stesso giorno.
                bool oltre = false;
                for (std::size_t k = 0; k < s.items.size(); ++k)
                    if (const auto altro = comincia(s.items[k], p); altro && ((k < i && *altro > ora) || (k > i && *altro < ora))) oltre = true;
                if (oltre) x.messaggio += ". Con questo orario va oltre altri elementi del turno: scriverla nel suo posto, in ordine di orario";
            } else {
                x.messaggio = "nel turno " + s.code + " la corsa " + vecchia + " dal " + data(giorni.from) + " non gira piu': lasciarla scritta, serve ai giorni prima";
            }
            if (a_pezzi && (nuova || corretta))
                x.messaggio += ". Il turno ne fa un pezzo: controllare le fermate del pezzo e, se c'e' l'orario del passaggio, scrivere quello nuovo";
            u.da_vedere.push_back(x);
        }
    for (const kzero::Shift& s : p.shifts) {
        if (corretta || std::none_of(s.items.begin(), s.items.end(), [&](const kzero::ShiftItem& i) { return i.is_trip && i.trip.trip.code == vecchia; })) continue;
        std::vector<std::string> date;
        for (const kzero::DayAssignment& a : p.day_assignments)
            if (a.shift.code == s.code && a.date >= giorni.from && a.date <= giorni.to) date.push_back(data(a.date));
        if (!date.empty())
            u.da_vedere.push_back({"assegnazioni", s.code, vecchia, nuova ? nuova->trip : Code(), "",
                                   "il turno " + s.code + " ha assegnazioni del singolo giorno in cui la corsa " + vecchia + " non gira piu' (" + elenco_di(date) +
                                       "): controllare che il turno ci sia ancora"});
    }
    if (corretta) return;
    for (const kzero::Block& b : p.blocks)
        for (const kzero::Ref& t : b.trips)
            if (t.code == vecchia)
                u.da_vedere.push_back({"blocco", b.code, vecchia, nuova ? nuova->trip : Code(), "",
                                       nuova ? "nel blocco " + b.code + " aggiungi anche la corsa " + nuova->trip + ", senza togliere " + vecchia
                                             : "nel blocco " + b.code + " la corsa " + vecchia + " dal " + data(giorni.from) + " non gira piu'"});
    for (const kzero::CompanySettings& s : p.company_settings)
        if (s.trip_modes && nuova)
            for (const kzero::ModeEntry& m : s.trip_modes->by_trip)
                if (m.trip && m.trip->code == vecchia)
                    u.da_vedere.push_back({"modo_corse", s.company.code, vecchia, nuova->trip, "",
                                           std::string("la scelta \"") + (m.mode == kzero::TripModeKind::Out ? "out" : "tachigrafo") + "\" scritta per la corsa " + vecchia +
                                               " (aziende.json, modo_corse, azienda " + s.company.code + ") non vale per " + nuova->trip + ": se serve, scriverla anche per lei"});
}

// Chi usa un elemento che se ne va, fuori dal registro (via: i codici che se ne vanno; nostri: tutti gli elementi del registro).
struct CheSeNeVa {
    std::set<Code> corse, servizi, gruppi, calendari;
};
CheSeNeVa codici_del_registro(const LineRegister& r) {
    CheSeNeVa x;
    for (const ServiceLine& l : r.lines)
        if (!l.service.empty()) {
            x.servizi.insert(l.service);
            x.gruppi.insert(l.group);
            x.calendari.insert(l.calendar);
        }
    for (const LineTrip& t : r.trips)
        for (const LineTripVersion& v : t.versions) {
            x.corse.insert(v.trip);
            x.calendari.insert(v.calendar);
        }
    return x;
}
std::vector<std::string> usati(const kzero::Package& p, const CheSeNeVa& via, const CheSeNeVa& nostri) {
    std::vector<std::string> out;
    const auto usa = [&](const std::set<Code>& quali, const Code& c, const char* cosa, const std::string& chi) {
        if (!quali.count(c)) return;
        const std::string m = std::string(cosa) + " " + c + " e' usat" + (cosa[1] == 'a' ? "a" : "o") + " " + chi;
        if (std::find(out.begin(), out.end(), m) == out.end()) out.push_back(m);
    };
    for (const kzero::Shift& s : p.shifts) {
        usa(via.calendari, s.calendar.code, "il calendario", "dal turno " + s.code);
        for (const kzero::ShiftItem& i : s.items) {
            if (i.is_trip) usa(via.corse, i.trip.trip.code, "la corsa", "dal turno " + s.code);
            else if (i.activity.calendar) usa(via.calendari, i.activity.calendar->code, "il calendario", "da un'attivita' del turno " + s.code);
        }
    }
    for (const kzero::Block& b : p.blocks)
        for (const kzero::Ref& t : b.trips) usa(via.corse, t.code, "la corsa", "dal blocco " + b.code);
    for (const kzero::CompanySettings& s : p.company_settings) {
        if (!s.trip_modes) continue;
        const std::string chi = "dal modo delle corse dell'azienda " + s.company.code + " (aziende.json, modo_corse)";
        for (const kzero::ModeEntry& m : s.trip_modes->by_trip)
            if (m.trip) usa(via.corse, m.trip->code, "la corsa", chi);
        for (const kzero::ModeEntry& m : s.trip_modes->by_service)
            if (m.service) usa(via.servizi, m.service->code, "il servizio", chi);
    }
    for (const kzero::FixedAssignment& f : p.fixed) usa(via.calendari, f.calendar.code, "il calendario", "dal servizio fisso " + f.code);
    for (const kzero::School& s : p.schools)
        if (s.calendar) usa(via.calendari, s.calendar->code, "il calendario", "dalla scuola " + s.code);
    for (const kzero::Calendar& c : p.calendars) {
        if (nostri.calendari.count(c.code)) continue;
        if (c.base) usa(via.calendari, c.base->code, "il calendario", "dal calendario " + c.code);
        for (const auto* x : {&c.adds, &c.removes})
            for (const kzero::CalendarLink& l : *x)
                if (l.kind == kzero::CalendarLinkKind::Calendar) usa(via.calendari, l.ref.code, "il calendario", "dal calendario " + c.code);
    }
    for (const kzero::Service& s : p.services)
        if (!nostri.servizi.count(s.code)) usa(via.calendari, s.calendar.code, "il calendario", "dal servizio " + s.code);
    for (const kzero::Trip& t : p.trips) {
        if (nostri.corse.count(t.code)) continue;
        usa(via.calendari, t.calendar.code, "il calendario", "dalla corsa " + t.code);
        for (const kzero::Ref& s : t.services) usa(via.servizi, s.code, "il servizio", "dalla corsa " + t.code);
        for (const kzero::Passage& x : t.passages) {
            for (const kzero::PassageCount& c : x.persons) usa(via.gruppi, c.group.code, "il gruppo", "dalla corsa " + t.code);
            for (const kzero::TransferHalf& h : x.transfers) usa(via.gruppi, h.group.code, "il gruppo", "dalla corsa " + t.code);
        }
    }
    for (const kzero::ServiceCard& s : p.service_cards)
        for (const kzero::CardVersion& v : s.versions) usa(via.calendari, v.card.base_calendar, "il calendario", "dalla scheda " + s.code);
    return out;
}

// --- Gli errori nuovi di kzero controlla ----------------------------------------------------------------------------------------------------

// Un errore e' lo stesso di prima se ha lo stesso controllo e gli stessi elementi, non la stessa posizione (togliendo un elemento le posizioni
// scorrono). Uno che c'era gia' in altri giorni e' nuovo per i giorni in piu'.
struct Chiave {
    std::string testo;
    bool operator<(const Chiave& o) const { return testo < o.testo; }
};
Chiave chiave_di(const kzero::Problem& p) {
    std::string k = std::to_string(static_cast<int>(p.check)) + "|" + std::to_string(p.variant);
    for (const kzero::Param& x : p.params) {
        if (x.kind == kzero::Param::Kind::Days || x.name == "prima") continue;   // "prima": la posizione di un codice doppio
        k += "|" + x.name + "=" + x.text + ":" + std::to_string(x.number) + ":" + std::to_string(x.decimal);
    }
    return {k};
}
void errori_nuovi(const Lettura& prima, const Lettura& dopo, Uscita& u) {
    struct Visti {
        int quanti = 0;
        std::set<Day> giorni;
    };
    const auto errori = [](const Lettura& l) {
        std::vector<kzero::Problem> v;
        for (kzero::Problem& p : kzero::check_package(l.pacchetto))
            if (definizione_controllo(p.check).livello == Livello::Errore) v.push_back(std::move(p));
        return v;
    };
    std::map<Chiave, Visti> gia;
    for (const kzero::Problem& p : errori(prima)) {
        Visti& x = gia[chiave_di(p)];
        ++x.quanti;
        for (const kzero::Param& q : p.params)
            if (q.kind == kzero::Param::Kind::Days) x.giorni.insert(q.days.begin(), q.days.end());
    }
    for (kzero::Problem& p : errori(dopo)) {
        const auto it = gia.find(chiave_di(p));
        bool con_giorni = false, nuovo = it == gia.end();
        for (kzero::Param& q : p.params) {
            if (q.kind != kzero::Param::Kind::Days) continue;
            con_giorni = true;
            if (it == gia.end()) continue;
            q.days.erase(std::remove_if(q.days.begin(), q.days.end(), [&](Day d) { return it->second.giorni.count(d) > 0; }), q.days.end());
            nuovo = nuovo || !q.days.empty();
        }
        if (!con_giorni && it != gia.end()) nuovo = --it->second.quanti < 0;
        if (nuovo) u.errori.push_back(std::move(p));
    }
}

// I problemi nel messaggio di un rifiuto (K-ERR-076 e K-ERR-078). Un rifiuto con --scrivi non lascia nessuna voce nel registro degli accessi: non puo'
// mostrare quello che la voce dovrebbe dire, quindi mai dati personali o particolari, neanche con le opzioni, e gli elementi solo con il codice. In
// anteprima (K-046) la voce c'e', scritta prima del calcolo con le classi delle opzioni: con le opzioni il rifiuto le segue, e dice quale errore e' e i
// nomi. vista: le classi che questo rifiuto puo' mostrare (kNessunaClasse con --scrivi). Quelli che rivelano un dato particolare che non si puo'
// mostrare si contano soltanto, e fermano come gli altri.
std::string problemi_di_un_rifiuto(const std::vector<kzero::Problem>& v, const Lettura& l, const Visibilita& vista) {
    const bool con_i_nomi = vista.personali || vista.particolari;
    const Presentatore pr(con_i_nomi ? &l.pacchetto : nullptr, con_i_nomi ? &l.versioni : nullptr, vista);
    const ProblemiMostrati f = problemi_mostrati(v, tutti_i_controlli(), l, vista);
    std::vector<std::string> t;
    for (const std::size_t i : f.mostrati) t.push_back(definizione_controllo(v[i].check).codice + ": " + pr.messaggio(v[i]));
    if (f.errori_riservati)
        t.push_back(std::to_string(f.errori_riservati) + (f.errori_riservati == 1 ? " errore" : " errori") +
                    " sui dati particolari (salute): qui si dice solo quanti sono; quali, in anteprima con --includi-dati-particolari.");
    return elenco_di(t, " ");
}

// --- Il comando -----------------------------------------------------------------------------------------------------------------------------------

std::vector<Code> codici_separati(const std::string& t) {
    std::vector<Code> v;
    for (const std::string& c : kzero::righe::dividi(t, ';')) {
        if (c.empty()) continue;
        if (!kzero::righe::codice_ok(c)) throw ErroreKZero(Errore::ValoreScrittoMale, "--linee e' un elenco di codici separati da \";\" (es. \"LN-000001;LN-000002\").");
        if (std::find(v.begin(), v.end(), c) == v.end()) v.push_back(c);
    }
    return v;
}

// I codici degli elementi: le versioni nuove, e le linee che hanno la prima versione o non ne hanno piu'. Un codice gia' usato si salta.
void codici_degli_elementi(LineRegister& r, const kzero::Package& p) {
    std::set<Code> usati = kzero::all_codes(p, true);
    for (const kzero::ServiceCard& s : p.service_cards)
        for (const kzero::CardVersion& v : s.versions)
            for (const Code& c : {v.service, v.group, v.trip, v.calendar})
                if (!c.empty()) usati.insert(c);
    const auto libero = [&](const std::string& voluto) {
        std::string c = voluto;
        for (int k = 2; usati.count(c); ++k) c = voluto + "-" + std::to_string(k);
        usati.insert(c);
        return c;
    };
    for (LineTrip& t : r.trips)
        for (LineTripVersion& v : t.versions)
            if (v.trip.empty()) {
                const std::string coda = t.code + (v.number > 1 ? "-V" + std::to_string(v.number) : std::string());
                v.trip = libero("C-" + coda);
                v.calendar = libero("CAL-" + coda);
            }
    for (ServiceLine& l : r.lines) {
        const bool con_corse = ha_versioni(r, l.code);
        if (con_corse && l.service.empty()) {
            l.service = libero("S-" + l.code);
            l.group = libero("G-" + l.code);
            l.calendar = libero("CAL-" + l.code);
        } else if (!con_corse) {
            l.service.clear();
            l.group.clear();
            l.calendar.clear();
        }
    }
}

// Le regole che valgono per ogni scrittura, sulle versioni toccate: niente sopra un'altra versione, niente dopo la fine di una linea, il
// contenuto che torna, almeno un giorno se la versione e' tutta dentro il periodo del pacchetto (anche per quella di prima, accorciata).
void verifica(const LineRegister& r, const kzero::Package& p, const kzero::Index& idx, const std::set<std::pair<Code, int>>& toccate) {
    for (const LineTrip& t : r.trips)
        for (const LineTripVersion& v : t.versions) {
            if (!toccate.count({t.code, v.number})) continue;
            if (v.valid.to < v.valid.from)
                non_ammessa("la versione " + std::to_string(v.number) + " della corsa " + t.code + " finirebbe (" + data(v.valid.to) + ") prima di cominciare (" +
                            data(v.valid.from) + ")");
            for (const LineTripVersion& w : t.versions)
                if (w.number != v.number && v.valid.from <= w.valid.to && w.valid.from <= v.valid.to)
                    non_ammessa(nome_versione(t.code, v) + " va sopra " + nome_versione(t.code, w) + ": le versioni di una corsa non si sovrappongono");
            for (const kzero::LinePart& x : v.lines)
                if (const ServiceLine* l = r.line(x.line.code); l && l->end && v.valid.to >= l->end->from)
                    non_ammessa(nome_versione(t.code, v) + " fa la linea " + l->code + ", che finisce il " + data(l->end->from) + ": da quel giorno nessuna corsa la fa "
                                "(kzero fine-linee --togli annulla la fine)");
            const kzero::LineContent c = kzero::line_content_fault(v, r, idx);
            if (c.fault != kzero::LineContentFault::None) non_ammessa(contenuto_testo(c, v.stops));
            const DateRange pk = p.manifest.period;
            if (v.valid.from >= pk.from && v.valid.to <= pk.to && kzero::line_version_days(v, v.valid, idx) == 0)
                non_ammessa(nome_versione(t.code, v) + " non girerebbe in nessun giorno (" + giorni_testo(v.days) + ", calendario di base " + v.base +
                            "): controllare i giorni, il calendario o le date; una versione che non serve piu' si toglie (kzero togli-corsa-linea)");
        }
}

// P13: il calendario di base comincia dopo la versione, o finisce prima: in quei giorni la corsa non gira, e nessun altro lo direbbe.
void base_piu_corta(const LineTrip& t, const LineTripVersion& v, const kzero::Index& idx, Uscita& u) {
    DateRange r = v.valid;
    std::set<Code> visti;
    Code comincia_lui, finisce_lui;
    for (const kzero::Calendar* k = idx.calendar(v.base); k && visti.insert(k->code).second; k = k->base ? idx.calendar(k->base->code) : nullptr) {
        if (k->range.from > r.from) {
            r.from = k->range.from;
            comincia_lui = k->code;
        }
        if (k->range.to < r.to) {
            r.to = k->range.to;
            finisce_lui = k->code;
        }
    }
    const std::string chi = "Corsa " + t.code + ", versione " + std::to_string(v.number) + " (" + periodo(v.valid) + "): ";
    if (!comincia_lui.empty())
        u.informazioni.push_back(chi + "il calendario di base " + comincia_lui + " comincia il " + data(r.from) + ": prima di quel giorno la corsa non gira.");
    if (!finisce_lui.empty())
        u.informazioni.push_back(chi + "il calendario di base " + finisce_lui + " finisce il " + data(r.to) + ": dopo quel giorno la corsa non gira.");
}

struct Comando {
    const Lettura& vecchia;
    const Parametri& par;
    const std::vector<std::string>& righe;
    const kzero::Package& p;
    const kzero::Index idx;
    LineRegister r;
    Uscita u;
    std::string nota;
    std::set<std::pair<Code, int>> toccate;
    kzero::LineMark segno;
    // Le corse (corse.json) che finiscono, cambiano o seguono: per dire chi le usa, dopo aver dato i codici agli elementi.
    struct Seguito {
        Code vecchia, corsa;     // la corsa di prima in corse.json; la corsa di linea
        int nuova = 0;           // la versione che la segue (0: nessuna)
        DateRange giorni;
        bool corretta = false;
    };
    std::vector<Seguito> seguiti;

    Comando(const Lettura& v, const Parametri& q, const std::vector<std::string>& rr) : vecchia(v), par(q), righe(rr), p(v.pacchetto), idx(v.pacchetto), r(v.pacchetto.line_register) {
        r.present = true;
        segno = {{par.riferimento, par.data_sblocco ? *par.data_sblocco : 0}, par.utente};
    }

    kzero::LineInput leggi(kzero::LineInputMode m) const {
        kzero::LineInput in = kzero::parse_line_input(righe, m);
        if (in.fault != kzero::LineInputFault::None) errore_righe(in);
        return in;
    }
    void applica(LineTripVersion& v, const kzero::LineInput& in, bool da_zero, std::vector<std::string>* cosa = nullptr) {
        const kzero::LineApply a = kzero::apply_line_input(v, in, da_zero, r, idx);
        if (a.refusal != kzero::LineApply::Refusal::None) rifiuto(a);
        if (cosa) *cosa = a.what;
        if (a.stops_changed)
            u.informazioni.push_back(std::string("Le fermate sono cambiate: i km delle fermate vicine") +
                                     ((v.total_loaded_km || v.total_empty_km) && !in.totals_set ? " e i km totali restano quelli di prima" : " restano quelli di prima") +
                                     ". Riscriverli se il committente li ha cambiati.");
    }
    LineTrip corsa_nuova(const kzero::LineInput& in, std::vector<kzero::LinePart> linee_date) {
        if (!in.trip_name) non_ammessa("per la corsa serve anche \"corsa: ...\" (il suo nome)");
        if (!in.from) non_ammessa("per la corsa serve anche \"dal: ...\"");
        if (!in.to) non_ammessa("per la corsa serve anche \"al: ...\": il programma non inventa una fine");
        LineTrip t;
        t.code = kzero::line_trip_code(++r.last_trip);
        t.name = *in.trip_name;
        t.external = in.trip_external.value_or(std::vector<kzero::ExternalCode>());
        t.mark = segno;
        LineTripVersion v;
        v.number = 1;
        v.valid = {*in.from, *in.to};
        v.mark = segno;
        v.lines = std::move(linee_date);
        applica(v, in, true);
        t.versions.push_back(v);
        toccate.insert({t.code, 1});
        u.versioni.push_back({t.code, 1, "nuova", std::nullopt, v.valid, {}});
        u.corsa = t.code;
        u.versione = 1;
        return t;
    }

    void nuova_linea() {
        const kzero::Contract* ct = idx.contract(par.contratto);
        if (!ct) non_ammessa("il contratto '" + par.contratto + "' non c'e' nel pacchetto (contratti.json)");
        const kzero::LineInput in = leggi(kzero::LineInputMode::NewLine);
        if (!in.name) non_ammessa("serve \"nome: ...\" (il nome della linea)");
        ServiceLine l;
        l.code = kzero::line_code(++r.last_line);
        l.name = *in.name;
        l.contract = kzero::Ref{ct->code, {}};
        l.external = in.external.value_or(std::vector<kzero::ExternalCode>());
        l.mark = segno;
        if (in.lot) {
            lotto_della_linea(r, p, vecchia, *in.lot, ct->code, segno, u);
            l.lot = kzero::Ref{*in.lot, {}};
        }
        r.lines.push_back(l);
        if (in.any_trip()) r.trips.push_back(corsa_nuova(in, {kzero::LinePart{kzero::Ref{l.code, {}}, std::nullopt, std::nullopt, {}}}));
        u.linee = {l.code};
        u.titolo = "Linea nuova: " + l.code + " (" + l.name + "), contratto " + ct->code + (l.lot ? ", lotto " + l.lot->code : std::string()) +
                   (u.corsa.empty() ? ". Ancora senza corse (kzero nuova-corsa-linea)." : ", con la corsa " + u.corsa + ".");
        nota = "linea nuova: " + l.code;
    }
    void nuova_corsa() {
        const kzero::LineInput in = leggi(kzero::LineInputMode::NewTrip);
        r.trips.push_back(corsa_nuova(in, {}));
        for (const kzero::LinePart& x : r.trips.back().versions.front().lines) u.linee.push_back(x.line.code);
        u.titolo = "Corsa di linea nuova: " + u.corsa + " (" + r.trips.back().name + "), linee " + elenco_di(u.linee) + ".";
        nota = "corsa di linea nuova: " + u.corsa;
    }

    // Da una data X. Decide la versione che vale il giorno X; una che comincia dopo resta dov'e'.
    void cambia() {
        LineTrip& t = corsa_di(r, par.corsa);
        const Day x = *par.dal;
        const kzero::LineInput in = leggi(kzero::LineInputMode::ChangeTrip);
        const LineTripVersion* quella = kzero::line_version_on(t, x);
        if (quella && quella->valid.from == x)
            non_ammessa(nome_versione(t.code, *quella) + " comincia proprio il " + data(x) + ": si cambia con kzero correggi-corsa-linea --versione " +
                        std::to_string(quella->number));
        const bool buco = !quella;
        if (buco) quella = kzero::line_version_before(t, x);
        if (!quella)
            non_ammessa("prima del " + data(x) + " la corsa " + t.code + " non ha nessuna versione: per farla cominciare prima si corregge la prima versione (kzero "
                        "correggi-corsa-linea), per un'altra corsa kzero nuova-corsa-linea");
        if (buco && !in.to)
            non_ammessa("il " + data(x) + " la corsa " + t.code + " non gira (l'ultima versione prima finisce il " + data(quella->valid.to) + "): serve \"al: ...\", il "
                        "programma non inventa una fine");
        const LineTripVersion base = *quella;
        LineTripVersion v = base;
        v.number = numero_nuovo(r, t);
        v.valid = {x, in.to.value_or(base.valid.to)};
        v.mark = segno;
        v.edits.clear();
        v.shortens.reset();
        v.before_line_end.reset();
        v.trip.clear();
        v.calendar.clear();
        if (v.valid.to < x) non_ammessa("\"al: " + data(v.valid.to) + "\" e' prima del " + data(x) + ", il giorno del cambio");
        applica(v, in, false, &u.cosa);
        if (!buco && u.cosa.empty())
            non_ammessa("nessun valore cambia" + std::string(in.to ? ": per cambiare solo la fine di una versione c'e' kzero correggi-corsa-linea" : ""));
        LineTripVersion& prima = *versione_di(t, base.number);
        if (!buco) {
            // La versione che vale il giorno X finisce il giorno prima. La fine tagliata da una linea e la sua traccia (P12) passano alla versione
            // nuova se ne eredita la fine e fa ancora la linea che l'ha messa; la versione nuova ricorda tutto, per ridarlo a quella di prima se la
            // si toglie.
            v.shortens = kzero::LineShortened{base.number, base.valid.to, x - 1, base.before_line_end};
            if (v.valid.to == base.valid.to && prima_fine(r, v) == prima_fine(r, base)) v.before_line_end = base.before_line_end;
            prima.valid.to = x - 1;
            prima.before_line_end.reset();
            u.versioni.push_back({t.code, base.number, "accorciata", base.valid, prima.valid, base.trip});
            toccate.insert({t.code, base.number});
        }
        seguiti.push_back({base.trip, t.code, v.number, {x, buco ? v.valid.to : base.valid.to}, false});
        t.versions.push_back(v);
        toccate.insert({t.code, v.number});
        u.versioni.push_back({t.code, v.number, "nuova", std::nullopt, v.valid, {}});
        u.corsa = t.code;
        u.versione = v.number;
        for (const kzero::LinePart& y : v.lines) u.linee.push_back(y.line.code);
        u.titolo = "Corsa di linea " + t.code + " (" + t.name + ") cambiata dal " + data(x) + ": versione " + std::to_string(v.number) + ", dal contenuto della versione " +
                   std::to_string(base.number) + ". I giorni prima del " + data(x) + " non cambiano.";
        nota = "corsa di linea cambiata: " + t.code + ", versione " + std::to_string(v.number);
    }

    void correggi_versione() {
        LineTrip& t = corsa_di(r, par.corsa);
        LineTripVersion* v = versione_di(t, par.versione);
        if (!v) non_trovata("La corsa di linea " + t.code + " non ha la versione " + std::to_string(par.versione));
        const kzero::LineInput in = leggi(kzero::LineInputMode::CorrectVersion);
        const LineTripVersion com_era = *v;
        if (in.from) v->valid.from = *in.from;
        if (in.to) v->valid.to = *in.to;
        if (v->valid.to < v->valid.from) non_ammessa("la versione finirebbe (" + data(v->valid.to) + ") prima di cominciare (" + data(v->valid.from) + ")");
        std::vector<std::string> cosa;
        applica(*v, in, false, &cosa);
        traccia_con_la_sua_linea(r, t, *v, prima_fine(r, com_era));
        const bool contenuto = !cosa.empty();
        if (v->valid.to != com_era.valid.to) cosa.insert(cosa.begin(), "al");
        if (v->valid.from != com_era.valid.from) cosa.insert(cosa.begin(), "dal");
        if (cosa.empty()) non_ammessa("nessun valore cambia");
        v->edits.push_back({segno, cosa});   // la correzione resta scritta; il codice della corsa e' lo stesso
        u.cosa = cosa;
        u.corsa = t.code;
        u.versione = v->number;
        for (const kzero::LinePart& y : v->lines) u.linee.push_back(y.line.code);
        toccate.insert({t.code, v->number});
        u.versioni.push_back({t.code, v->number, "corretta", com_era.valid, v->valid, v->trip});
        if (contenuto) seguiti.push_back({v->trip, t.code, v->number, v->valid, true});
        u.titolo = "Corsa di linea " + t.code + " (" + t.name + "), versione " + std::to_string(v->number) + ": corretta, con lo stesso codice della corsa (" + v->trip + ").";
        nota = "corsa di linea corretta: " + t.code + ", versione " + std::to_string(v->number);
    }
    void correggi_corsa() {
        LineTrip& t = corsa_di(r, par.corsa);
        const kzero::LineInput in = leggi(kzero::LineInputMode::CorrectTrip);
        if (in.trip_name && *in.trip_name != t.name) {
            t.name = *in.trip_name;
            u.cosa.push_back("nome");
        }
        esterni(t.external, in.trip_external);
        if (u.cosa.empty()) non_ammessa("nessun valore cambia (il nome e i codici della corsa; per il resto serve --versione)");
        t.edits.push_back({segno, u.cosa});
        u.corsa = t.code;
        u.titolo = "Corsa di linea " + t.code + ": corretta (" + t.name + "). Vale per tutte le sue versioni.";
        nota = "corsa di linea corretta: " + t.code;
    }
    void esterni(std::vector<kzero::ExternalCode>& ci_sono, const std::optional<std::vector<kzero::ExternalCode>>& nuovi) {
        if (!nuovi) return;
        const bool uguali = ci_sono.size() == nuovi->size() && std::equal(ci_sono.begin(), ci_sono.end(), nuovi->begin(), [](const auto& a, const auto& b) {
                                return a.system == b.system && a.type == b.type && a.code == b.code;
                            });
        if (uguali) return;
        ci_sono = *nuovi;
        u.cosa.push_back("codici_esterni");
    }
    void correggi_linea() {
        const Code codice = par.linea;
        const kzero::LineInput in = leggi(kzero::LineInputMode::CorrectLine);
        ServiceLine& l = linea_di(r, codice);
        if (in.name && *in.name != l.name) {
            l.name = *in.name;
            u.cosa.push_back("nome");
        }
        esterni(l.external, in.external);
        if (in.lot_set && in.lot != (l.lot ? std::optional<Code>(l.lot->code) : std::nullopt)) {
            if (in.lot) lotto_della_linea(r, p, vecchia, *in.lot, l.contract.code, segno, u);
            l.lot = in.lot ? std::optional<kzero::Ref>(kzero::Ref{*in.lot, {}}) : std::nullopt;
            u.cosa.push_back("lotto");
        }
        if (u.cosa.empty()) non_ammessa("nessun valore cambia (il contratto non si cambia: si toglie la linea e si rifa')");
        l.edits.push_back({segno, u.cosa});
        u.linee = {l.code};
        u.titolo = "Linea " + l.code + ": corretta (" + l.name + (l.lot ? ", lotto " + l.lot->code : std::string(", nessun lotto")) + ").";
        nota = "linea corretta: " + l.code;
    }

    // Le linee di --linee, o tutte quelle del lotto.
    std::vector<Code> quali_linee() {
        if (par.lotto.empty() == par.linee.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --linee (una o piu', separate da \";\") oppure --lotto.");
        std::vector<Code> v;
        if (!par.linee.empty()) {
            v = codici_separati(par.linee);
            if (v.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --linee (una o piu', separate da \";\") oppure --lotto.");
            for (const Code& c : v) linea_di(r, c);
            return v;
        }
        u.lotto = par.lotto;
        if (!r.lot(par.lotto)) non_trovata("Il lotto '" + par.lotto + "' non c'e' nel registro");
        for (const ServiceLine& l : r.lines)
            if (l.lot && l.lot->code == par.lotto) v.push_back(l.code);
        if (v.empty()) non_ammessa("il lotto " + par.lotto + " non ha nessuna linea");
        std::vector<std::string> altri;
        for (const kzero::ServiceLot& g : p.lots)
            if (g.code == par.lotto)
                for (const kzero::Ref& s : g.services)
                    if (std::none_of(r.lines.begin(), r.lines.end(), [&](const ServiceLine& l) { return l.service == s.code; })) altri.push_back(s.code);
        if (!altri.empty()) u.informazioni.push_back("Nel lotto " + par.lotto + " ci sono anche servizi che non sono linee: non cambiano (" + elenco_di(altri) + ").");
        return v;
    }
    void fine() {
        if (!par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: il primo giorno in cui la linea non si fa piu'.");
        if (par.decisa_da.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --decisa-da: committente o azienda.");
        if (par.decisa_da != "committente" && par.decisa_da != "azienda")
            throw ErroreKZero(Errore::ValoreNonAmmesso, "--decisa-da e' uno di questi: azienda, committente.");
        const Day x = *par.dal;
        std::vector<Code> finiscono;
        for (const Code& c : quali_linee()) {
            const ServiceLine& l = linea_di(r, c);
            if (!l.end) {
                finiscono.push_back(c);
            } else if (l.end->from < x) {
                u.informazioni.push_back("La linea " + c + " finisce gia' il " + data(l.end->from) + ", prima del " + data(x) + ": resta com'e'.");
            } else {
                non_ammessa("la linea " + c + " ha gia' una fine, il " + data(l.end->from) + ": per cambiarla prima annullarla (kzero fine-linee --linee " + c + " --togli)");
            }
        }
        if (finiscono.empty()) non_ammessa("le linee indicate sono gia' finite tutte prima del " + data(x));
        const auto finisce = [&](const Code& c) { return std::find(finiscono.begin(), finiscono.end(), c) != finiscono.end(); };
        // Si rifiuta, con l'elenco, prima di cambiare qualcosa: mai tagliare fermate da solo.
        std::vector<std::string> insieme, dopo;
        for (const LineTrip& t : r.trips)
            for (const LineTripVersion& v : t.versions) {
                std::vector<std::string> altre;
                bool una = false;
                for (const kzero::LinePart& y : v.lines) {
                    if (finisce(y.line.code)) una = true;
                    else altre.push_back(y.line.code);
                }
                if (!una || v.valid.to < x) continue;
                if (v.valid.from >= x) dopo.push_back(nome_versione(t.code, v));
                else if (!altre.empty()) insieme.push_back(nome_versione(t.code, v) + " fa anche " + elenco_di(altre));
            }
        if (!insieme.empty())
            non_ammessa("dal " + data(x) + " " + elenco_di(insieme, "; ") + ", che non e' tra le linee che finiscono. Prima cambiare la corsa da quel giorno senza la linea che finisce (kzero "
                        "cambia-corsa-linea --dal " + data(x) + ")");
        if (!dopo.empty()) non_ammessa(elenco_di(dopo, "; ") + ": comincia dal " + data(x) + " in poi. Prima toglierla (kzero togli-corsa-linea)");
        const LineRegister com_era = r;
        for (const Code& c : finiscono) {
            linea_di(r, c).end = kzero::LineEnd{x, par.decisa_da == "azienda" ? kzero::LineEndBy::Company : kzero::LineEndBy::Client, segno};
            u.linee.push_back(c);
        }
        // Una versione gia' tagliata, con la fine poi riscritta a mano, che fa anche una linea che adesso finisce prima di quella che l'aveva tagliata.
        for (LineTrip& t : r.trips)
            for (LineTripVersion& v : t.versions) traccia_con_la_sua_linea(r, t, v, prima_fine(com_era, v));
        for (LineTrip& t : r.trips)
            for (LineTripVersion& v : t.versions) {
                if (v.valid.to < x || std::none_of(v.lines.begin(), v.lines.end(), [&](const kzero::LinePart& y) { return finisce(y.line.code); })) continue;
                const DateRange prima = v.valid;
                v.before_line_end = v.valid.to;
                v.valid.to = x - 1;
                toccate.insert({t.code, v.number});
                u.versioni.push_back({t.code, v.number, "accorciata", prima, v.valid, v.trip});
                seguiti.push_back({v.trip, t.code, 0, {x, prima.to}, false});
            }
        u.titolo = (u.lotto.empty() ? std::string("Fine") : "Fine del lotto " + u.lotto) + " dal " + data(x) + ", decisa " +
                   (par.decisa_da == "azienda" ? "dall'azienda" : "dal committente") + ": " + elenco_di(u.linee) + ". Dal " + data(x) + " nessuna corsa " +
                   (u.linee.size() > 1 ? "le" : "la") + " fa" +
                   (std::any_of(u.linee.begin(), u.linee.end(), [&](const Code& c) { return linea_di(r, c).lot.has_value(); })
                        ? (u.linee.size() > 1 ? "; nel loro lotto restano." : "; nel suo lotto resta.")
                        : ".");
        nota = "fine di linee: " + elenco_di(u.linee);
    }
    void fine_annullata() {
        std::vector<Code> v = quali_linee();
        std::set<Day> fini;
        std::vector<Code> con_fine;
        for (const Code& c : v)
            if (const ServiceLine& l = linea_di(r, c); l.end) {
                con_fine.push_back(c);
                fini.insert(l.end->from);
            } else if (par.lotto.empty()) {
                non_ammessa("la linea " + c + " non ha una fine da annullare");
            }
        if (con_fine.empty()) non_ammessa("nessuna linea del lotto " + par.lotto + " ha una fine da annullare");
        if (!par.lotto.empty() && fini.size() > 1)
            non_ammessa("le linee del lotto " + par.lotto + " finiscono in giorni diversi: indicare quali con --linee");
        const auto annullata = [&](const Code& c) { return std::find(con_fine.begin(), con_fine.end(), c) != con_fine.end(); };
        const LineRegister com_era = r;
        // Le versioni tagliate da queste fini: la fine si rida' solo se e' ancora quella messa dal comando.
        for (LineTrip& t : r.trips)
            for (LineTripVersion& w : t.versions) {
                if (!w.before_line_end) continue;
                if (std::none_of(w.lines.begin(), w.lines.end(), [&](const kzero::LinePart& y) { return annullata(y.line.code); })) continue;
                const Day x = *prima_fine(r, w);
                for (const kzero::LinePart& y : w.lines)
                    if (const ServiceLine* l = r.line(y.line.code); l && l->end && !annullata(l->code))
                        non_ammessa(nome_versione(t.code, w) + " fa anche la linea " + l->code + ", finita insieme: annullare la fine di tutte e due (--linee \"" +
                                    elenco_di([&] {
                                        std::vector<std::string> tutte(con_fine.begin(), con_fine.end());
                                        tutte.push_back(l->code);
                                        return tutte;
                                    }(), ";") + "\")");
                if (w.valid.to != x - 1)
                    non_ammessa(nome_versione(t.code, w) + " non finisce piu' il " + data(x - 1) + ", il giorno messo dalla fine della linea: la sua fine e' stata cambiata "
                                "dopo, e il programma non sa quale ridarle. Prima rimetterla (\"al: " + data(x - 1) + "\") con kzero correggi-corsa-linea");
            }
        for (const Code& c : con_fine) {
            linea_di(r, c).end.reset();
            u.linee.push_back(c);
        }
        for (LineTrip& t : r.trips) {
            for (LineTripVersion& w : t.versions) {
                if (!w.before_line_end || std::none_of(w.lines.begin(), w.lines.end(), [&](const kzero::LinePart& y) { return annullata(y.line.code); })) continue;
                const DateRange prima = w.valid;
                ridai_la_fine(r, t, w, *w.before_line_end);
                w.before_line_end.reset();
                toccate.insert({t.code, w.number});
                u.versioni.push_back({t.code, w.number, "allungata", prima, w.valid, w.trip});
            }
            // La fine che una versione ridarebbe a quella di prima: non e' piu' quella tagliata, se la linea che l'aveva tagliata non finisce piu'.
            for (LineTripVersion& w : t.versions) {
                if (!w.shortens || !w.shortens->before_line_end) continue;
                const LineTripVersion* q = versione_di(t, w.shortens->version);
                if (q && prima_fine(r, *q) == prima_fine(com_era, *q)) continue;
                w.shortens->previous_end = *w.shortens->before_line_end;
                w.shortens->before_line_end.reset();
            }
        }
        u.titolo = "Fine annullata: " + elenco_di(u.linee) + (u.versioni.empty() ? ". Nessuna corsa cambia." : ". Le corse riprendono la fine che avevano.");
        nota = "fine di linee annullata: " + elenco_di(u.linee);
    }

    void segna_tolta(const Code& c, std::vector<int> versioni) { r.removed.push_back({c, std::move(versioni), segno}); }
    // Toglie le versioni indicate; se restano senza versioni, la corsa intera.
    void togli_versioni(const Code codice, std::vector<int> numeri) {
        LineTrip& t = corsa_di(r, codice);
        const LineTrip com_era = t;
        const auto quella = [&](int n) { return *std::find_if(com_era.versions.begin(), com_era.versions.end(), [&](const LineTripVersion& v) { return v.number == n; }); };
        for (int n : numeri) u.versioni.push_back({codice, n, "tolta", quella(n).valid, std::nullopt, quella(n).trip});
        if (numeri.size() == t.versions.size()) {
            r.trips.erase(std::find_if(r.trips.begin(), r.trips.end(), [&](const LineTrip& x) { return x.code == codice; }));
        } else {
            std::sort(numeri.begin(), numeri.end(), [&](int a, int b) { return quella(a).valid.from > quella(b).valid.from; });   // dall'ultima
            for (int n : numeri) togli_versione(r, t, n, numeri);
            for (const LineTripVersion& v : t.versions)
                if (const LineTripVersion prima = quella(v.number); prima.valid.to != v.valid.to) {
                    toccate.insert({codice, v.number});
                    u.versioni.push_back({codice, v.number, "allungata", prima.valid, v.valid, v.trip});
                }
        }
        std::sort(numeri.begin(), numeri.end());
        segna_tolta(codice, numeri);
    }
    void togli_corsa(bool una_versione) {
        LineTrip& t = corsa_di(r, par.corsa);
        std::vector<int> numeri;
        std::set<Code> linee;
        for (const LineTripVersion& v : t.versions) {
            if (una_versione && v.number != par.versione) continue;
            numeri.push_back(v.number);
            for (const kzero::LinePart& y : v.lines) linee.insert(y.line.code);
        }
        if (numeri.empty()) non_trovata("La corsa di linea " + t.code + " non ha la versione " + std::to_string(par.versione));
        u.corsa = t.code;
        u.versione = una_versione ? par.versione : 0;
        u.linee.assign(linee.begin(), linee.end());
        const bool tutta = numeri.size() == t.versions.size();
        u.titolo = "Corsa di linea " + t.code + " (" + t.name + "): " + (una_versione ? "tolta la versione " + std::to_string(par.versione) : std::string("tolta")) +
                   (tutta ? " (la corsa non c'e' piu'; il codice non si da' piu')." : ".");
        nota = "corsa di linea tolta: " + t.code + (una_versione ? ", versione " + std::to_string(par.versione) : std::string());
        togli_versioni(t.code, numeri);
    }
    void togli_linea() {
        const ServiceLine l = linea_di(r, par.linea);
        std::vector<std::string> insieme;
        std::map<Code, std::vector<int>> da_togliere;
        for (const LineTrip& t : r.trips)
            for (const LineTripVersion& v : t.versions) {
                if (!v.does(l.code)) continue;
                if (v.lines.size() > 1) insieme.push_back(nome_versione(t.code, v));
                da_togliere[t.code].push_back(v.number);
            }
        if (!insieme.empty())
            non_ammessa("la linea " + l.code + " non si toglie: " + elenco_di(insieme, "; ") + " la fa insieme a un'altra linea. Prima cambiare o togliere quella corsa");
        for (const auto& [corsa, numeri] : da_togliere) togli_versioni(corsa, numeri);
        r.lines.erase(std::find_if(r.lines.begin(), r.lines.end(), [&](const ServiceLine& x) { return x.code == l.code; }));
        segna_tolta(l.code, {});
        u.linee = {l.code};
        u.titolo = "Linea " + l.code + " (" + l.name + "): tolta" + (da_togliere.empty() ? std::string() : ", con le sue corse") + "; il codice non si da' piu'.";
        nota = "linea tolta: " + l.code;
    }

    void lotto() {
        const kzero::LineInput in = leggi(kzero::LineInputMode::Lot);
        u.lotto = par.lotto;
        auto it = std::find_if(r.lots.begin(), r.lots.end(), [&](const kzero::LineLot& x) { return x.code == par.lotto; });
        if (it == r.lots.end()) {
            const bool gia = std::any_of(p.lots.begin(), p.lots.end(), [&](const kzero::ServiceLot& g) { return g.code == par.lotto; });
            if (gia) {
                const kzero::ServiceLot& g = *std::find_if(p.lots.begin(), p.lots.end(), [&](const kzero::ServiceLot& y) { return y.code == par.lotto; });
                lotto_della_linea(r, p, vecchia, par.lotto, par.contratto.empty() ? g.contract.code : par.contratto, segno, u);
                u.titolo = "Lotto " + par.lotto + ": c'era gia' tra i gruppi di servizi, adesso e' anche nel registro.";
            } else {
                if (par.contratto.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Per un lotto nuovo serve --contratto (poi non si cambia).");
                if (!idx.contract(par.contratto)) non_ammessa("il contratto '" + par.contratto + "' non c'e' nel pacchetto (contratti.json)");
                if (kzero::all_codes(p, true).count(par.lotto)) non_ammessa("il codice " + par.lotto + " e' gia' di un altro elemento del pacchetto");
                r.lots.push_back({par.lotto, {}, kzero::Ref{par.contratto, {}}, {}, segno, {}, {}});
                u.titolo = "Lotto nuovo: " + par.lotto + ", contratto " + par.contratto + ".";
            }
            kzero::LineLot& x = r.lots.back();
            const std::string nome = x.name, nota_di_prima = x.note;
            if (in.name) x.name = *in.name;
            if (in.note) x.note = *in.note;
            if (gia && x.name != nome) u.cosa.push_back("nome");
            if (gia && x.note != nota_di_prima) u.cosa.push_back("nota");
        } else {
            if (!par.contratto.empty() && par.contratto != it->contract.code)
                non_ammessa("il lotto " + par.lotto + " e' del contratto " + it->contract.code + ": il contratto di un lotto non si cambia");
            if (in.name && *in.name != it->name) {
                it->name = *in.name;
                u.cosa.push_back("nome");
            }
            if (in.note && *in.note != it->note) {
                it->note = *in.note;
                u.cosa.push_back("nota");
            }
            if (u.cosa.empty()) non_ammessa("nessun valore cambia (il lotto " + par.lotto + " c'e' gia')");
            it->edits.push_back({segno, u.cosa});
            u.titolo = "Lotto " + par.lotto + ": corretto (" + it->name + ").";
        }
        nota = "lotto: " + par.lotto;
    }
    void lotto_tolto() {
        const auto it = std::find_if(r.lots.begin(), r.lots.end(), [&](const kzero::LineLot& x) { return x.code == par.lotto; });
        if (it == r.lots.end()) non_trovata("Il lotto '" + par.lotto + "' non c'e' nel registro");
        std::vector<std::string> sue;
        for (const ServiceLine& l : r.lines)
            if (l.lot && l.lot->code == par.lotto) sue.push_back(l.code);
        if (!sue.empty()) non_ammessa("il lotto " + par.lotto + " ha ancora delle linee (" + elenco_di(sue) + "): prima toglierle dal lotto (kzero correggi-linea, \"lotto: nessuno\")");
        r.lots.erase(it);
        segna_tolta(par.lotto, {});
        u.lotto = par.lotto;
        u.titolo = "Lotto " + par.lotto + ": tolto dal registro." +
                   (std::any_of(p.lots.begin(), p.lots.end(), [&](const kzero::ServiceLot& g) { return g.code == par.lotto; })
                        ? std::string(" Il gruppo di servizi in gruppi_servizi.json resta: ha servizi che non sono linee.")
                        : std::string());
        nota = "lotto tolto: " + par.lotto;
    }
};

// nel_rifiuto: le classi che il messaggio di un rifiuto puo' mostrare (problemi_di_un_rifiuto).
Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe, const Visibilita& nel_rifiuto) {
    if (!vecchia.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    Comando c(vecchia, par, righe);
    // Un registro cambiato a mano che non torna: prima si rimette com'era, se no i comandi ragionerebbero su dati sbagliati.
    {
        std::vector<kzero::Problem> v;
        kzero::check_line_register(vecchia.pacchetto, c.idx, v);
        for (const kzero::Problem& x : v)
            if (x.check == kzero::Check::LineRegisterInvalid || x.where.file == linee::kFile)
                non_ammessa("il registro delle linee ha un errore (" + problemi_di_un_rifiuto({x}, vecchia, nel_rifiuto) + ")");
    }
    c.u.azione = azione;
    switch (azione) {
        case Azione::NuovaLinea: c.nuova_linea(); break;
        case Azione::NuovaCorsa: c.nuova_corsa(); break;
        case Azione::Cambia: c.cambia(); break;
        case Azione::CorreggiVersione: c.correggi_versione(); break;
        case Azione::CorreggiCorsa: c.correggi_corsa(); break;
        case Azione::CorreggiLinea: c.correggi_linea(); break;
        case Azione::Fine: c.fine(); break;
        case Azione::FineAnnullata: c.fine_annullata(); break;
        case Azione::TogliLinea: c.togli_linea(); break;
        case Azione::TogliVersione: c.togli_corsa(true); break;
        case Azione::TogliCorsa: c.togli_corsa(false); break;
        case Azione::Lotto: c.lotto(); break;
        case Azione::LottoTolto: c.lotto_tolto(); break;
    }
    Uscita& u = c.u;
    codici_degli_elementi(c.r, vecchia.pacchetto);
    verifica(c.r, vecchia.pacchetto, c.idx, c.toccate);
    // Un elemento che se ne va e che qualcun altro usa: ci si ferma, con l'elenco.
    const CheSeNeVa prima = codici_del_registro(vecchia.pacchetto.line_register), dopo = codici_del_registro(c.r);
    CheSeNeVa via;
    const auto meno = [](const std::set<Code>& a, const std::set<Code>& b, std::set<Code>& out) {
        for (const Code& x : a)
            if (!b.count(x)) out.insert(x);
    };
    meno(prima.corse, dopo.corse, via.corse);
    meno(prima.servizi, dopo.servizi, via.servizi);
    meno(prima.gruppi, dopo.gruppi, via.gruppi);
    meno(prima.calendari, dopo.calendari, via.calendari);
    if (const std::vector<std::string> chi = usati(vecchia.pacchetto, via, prima); !chi.empty())
        non_ammessa(elenco_di(chi, "; ") + ": prima toglierlo da li'");
    for (VersioneToccata& x : u.versioni)
        if (x.elemento.empty()) {
            const LineTrip* t = c.r.trip(x.corsa);
            for (const LineTripVersion& v : t->versions)
                if (v.number == x.numero) x.elemento = v.trip;
        }
    for (const Comando::Seguito& s : c.seguiti) {
        const LineTripVersion* nuova = nullptr;
        if (const LineTrip* t = c.r.trip(s.corsa))
            for (const LineTripVersion& v : t->versions)
                if (v.number == s.nuova) nuova = &v;
        chi_la_usa(vecchia.pacchetto, s.vecchia, nuova, s.giorni, s.corretta, u);
    }
    Calcolo out;
    out.vecchia = vecchia;
    out.nuova = schede::con_documenti(vecchia, linee::documenti_dopo(vecchia, vecchia.pacchetto.line_register, c.r));
    const kzero::Index nidx(out.nuova.pacchetto);
    giorno_per_giorno(vecchia.pacchetto.line_register, out.nuova.pacchetto.line_register, c.idx, nidx, segno_data(par), u);
    for (const LineTrip& t : out.nuova.pacchetto.line_register.trips)
        for (const LineTripVersion& v : t.versions)
            if (std::any_of(u.versioni.begin(), u.versioni.end(), [&](const VersioneToccata& x) {
                    return x.corsa == t.code && x.numero == v.number && std::string(x.stato) != "accorciata";
                }))
                base_piu_corta(t, v, nidx, u);
    // Gli errori nuovi: "correggi" e "togli" si fermano per quelli nei dati, mai per quelli del piano (D1).
    errori_nuovi(vecchia, out.nuova, u);
    const bool si_ferma = azione == Azione::CorreggiVersione || azione == Azione::CorreggiCorsa || azione == Azione::CorreggiLinea || azione == Azione::TogliLinea ||
                          azione == Azione::TogliVersione || azione == Azione::TogliCorsa || azione == Azione::LottoTolto;
    if (const std::vector<kzero::Problem> v = u.errori_nei_dati(); si_ferma && !v.empty())
        throw ErroreKZero(Errore::ErroriNuoviNelPacchetto, "Linee non scritte: il pacchetto avrebbe " + std::string(v.size() == 1 ? "un errore nuovo" : "degli errori nuovi") +
                                                              ", e kzero giornata si fermerebbe. " + problemi_di_un_rifiuto(v, out.nuova, nel_rifiuto) +
                                                              " Prima sistemare i dati che usano la corsa. Niente e' cambiato.");
    // Gli avvisi del registro su quello che e' stato toccato (es. una versione fuori dalle date del contratto).
    std::vector<kzero::Problem> problemi;
    kzero::check_lines(out.nuova.pacchetto, nidx, problemi);
    for (const kzero::Problem& x : problemi) {
        Code corsa;
        int versione = 0;
        for (const kzero::Param& q : x.params) {
            if (q.name == "corsa") corsa = q.text;
            if (q.name == "versione") versione = static_cast<int>(q.number);
        }
        if (c.toccate.count({corsa, versione})) u.avvisi.push_back(x);
    }
    out.u = std::move(u);
    out.nota = c.nota;
    return out;
}

// --- L'uscita dei comandi che scrivono ----------------------------------------------------------------------------------------------------------

Json giornate_json(const Giornate& g) {
    Json v = Json::array();
    for (const DateRange& r : g.periodi) v.push_back({{"dal", data(r.from)}, {"al", data(r.to)}});
    return {{"quante", g.quante}, {"periodi", v}};
}
std::string giornate_testo(const Giornate& g) {
    std::vector<std::string> v;
    for (std::size_t i = 0; i < g.periodi.size() && i < 5; ++i)
        v.push_back(g.periodi[i].from == g.periodi[i].to ? "il " + data(g.periodi[i].from) : periodo(g.periodi[i]));
    if (g.periodi.size() > 5) v.push_back("...");
    return std::to_string(g.quante) + (g.quante == 1 ? " giornata" : " giornate") + ", " + elenco_di(v);
}
Json periodo_json(const std::optional<DateRange>& r) { return r ? Json{{"dal", data(r->from)}, {"al", data(r->to)}} : Json(nullptr); }

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Uscita& u = c.u;
    const bool cambia_o_correggi = u.azione == Azione::Cambia || u.azione == Azione::CorreggiVersione;
    // K-043: la regola di kzero controlla (problemi_mostrati.hpp), con le opzioni del comando; gli errori nuovi vengono da tutto il catalogo.
    const Visibilita vista{par.includi_dati_personali, par.includi_dati_particolari};
    const Presentatore pr(&c.nuova.pacchetto, &c.nuova.versioni, vista);
    std::vector<kzero::Problem> problemi = u.errori;
    problemi.insert(problemi.end(), u.avvisi.begin(), u.avvisi.end());
    const ProblemiMostrati f = problemi_mostrati(problemi, tutti_i_controlli(), c.nuova, vista);
    struct Mostrato {
        const DefinizioneControllo* d;
        std::string messaggio;
    };
    std::vector<Mostrato> errori, avvisi_registro;
    int piano_riservati = f.errori_del_piano;   // contati soltanto: tutti meno quelli mostrati
    for (const std::size_t i : f.mostrati) {
        const DefinizioneControllo& d = definizione_controllo(problemi[i].check);
        if (d.livello == Livello::Errore && d.piano) --piano_riservati;
        (d.livello == Livello::Errore ? errori : avvisi_registro).push_back({&d, pr.messaggio(problemi[i])});
    }
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = nome_azione(u.azione);
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento;
        j["data"] = data(segno_data(par));
        j["linee"] = u.linee;
        j["corsa"] = u.corsa.empty() ? Json(nullptr) : Json(u.corsa);
        j["versione"] = u.versione ? Json(u.versione) : Json(nullptr);
        j["lotto"] = u.lotto.empty() ? Json(nullptr) : Json(u.lotto);
        j["cosa_cambia"] = u.cosa;
        Json v = Json::array();
        for (const VersioneToccata& x : u.versioni)
            v.push_back({{"corsa", x.corsa}, {"versione", x.numero}, {"stato", x.stato}, {"prima", periodo_json(x.prima)}, {"dopo", periodo_json(x.dopo)}, {"elemento", x.elemento}});
        j["versioni"] = v;
        j["giornate_tolte"] = giornate_json(u.tolte);
        j["giornate_prima_della_data"] = giornate_json(u.passate);
        Json dv = Json::array();
        for (const DaVedere& x : u.da_vedere)
            dv.push_back({{"cosa", x.cosa}, {"elemento", x.elemento}, {"corsa", x.corsa}, {"corsa_nuova", x.corsa_nuova.empty() ? Json(nullptr) : Json(x.corsa_nuova)},
                          {"dove", x.dove.empty() ? Json(nullptr) : Json(x.dove)}, {"messaggio", x.messaggio}});
        j["da_aggiornare_a_mano"] = dv;
        j["informazioni"] = u.informazioni;
        Json ej = Json::array();
        for (const Mostrato& e : errori) ej.push_back({{"codice", e.d->codice}, {"piano", e.d->piano}, {"messaggio", e.messaggio}});
        j["errori_nuovi"] = ej;
        j["giornata_ferma"] = u.giornata_ferma();
        Json pj = Json::array();
        for (const Mostrato& a : avvisi_registro) pj.push_back({{"codice", a.d->codice}, {"messaggio", a.messaggio}});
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
    t += u.titolo + "\n";
    if (!u.cosa.empty()) t += "Cosa cambia: " + cosa_testo(u.cosa) + ".\n";
    for (const VersioneToccata& x : u.versioni) {
        t += "  " + x.corsa + " versione " + std::to_string(x.numero) + ": " + x.stato + ", " + periodo(x.dopo ? *x.dopo : *x.prima);
        if (x.prima && x.dopo && (x.prima->from != x.dopo->from || x.prima->to != x.dopo->to)) t += " (prima " + periodo(*x.prima) + ")";
        t += "; corsa " + x.elemento + ".\n";
    }
    if (u.tolte.quante)
        t += (cambia_o_correggi ? std::string("Giorni scoperti: la corsa girava e adesso no, ") : std::string("Non gira piu': ")) + giornate_testo(u.tolte) + ".\n";
    if (u.passate.quante)
        t += "Attenzione: cambiano anche giorni gia' passati alla data del comando (" + data(segno_data(par)) + "): " + giornate_testo(u.passate) + ".\n";
    for (const std::string& x : u.informazioni) t += x + "\n";
    if (!u.da_vedere.empty()) {
        t += "Da fare a mano (il programma non cambia i turni):\n";
        bool turni = false;
        for (const DaVedere& x : u.da_vedere) {
            t += "  - " + x.messaggio + ".\n";
            turni = turni || (x.cosa == "turno" && (!x.corsa_nuova.empty() || u.azione == Azione::CorreggiVersione));
        }
        if (turni)
            t += "  - guardare anche le attivita' vicine nel turno (es. il viaggio a vuoto prima della corsa): con l'orario nuovo possono accavallarsi.\n";
    }
    const auto errori_nuovi_testo = [&](bool piano, int riservati, const char* titolo) {
        std::string x;
        for (const Mostrato& e : errori)
            if (e.d->piano == piano) x += "  Errore " + e.d->codice + ": " + e.messaggio + "\n";
        if (riservati) x += "  " + riga_problemi_riservati(riservati, 0);
        if (!x.empty()) t += titolo + x;
    };
    errori_nuovi_testo(false, f.errori_riservati - piano_riservati, "ERRORI NUOVI nei dati: kzero giornata resta ferma finche' non si sistemano.\n");
    errori_nuovi_testo(true, piano_riservati, "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n");
    for (const Mostrato& a : avvisi_registro) t += "Avviso " + a.d->codice + ": " + a.messaggio + "\n";
    t += riga_problemi_riservati(0, f.avvisi_riservati);
    t += righe_non_verificati(f.non_verificati, false);
    t += "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) + (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return {t, 0};
}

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
    const campi::Righe r = campi::leggi(byte, kRigheLinee);
    if (r.motivo != campi::Motivo::Nessuno)
        throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(r.riga) + ": " + campi::spiegazione(r.motivo, kRigheLinee) + ". Niente e' cambiato.");
    return r.righe;
}

Azione azione_di(const DefinizioneComando& c, const Parametri& p) {
    if (c.nome == "nuova-linea") return Azione::NuovaLinea;
    if (c.nome == "nuova-corsa-linea") return Azione::NuovaCorsa;
    if (c.nome == "cambia-corsa-linea") return Azione::Cambia;
    if (c.nome == "correggi-corsa-linea") return p.versione ? Azione::CorreggiVersione : Azione::CorreggiCorsa;
    if (c.nome == "correggi-linea") return Azione::CorreggiLinea;
    if (c.nome == "fine-linee") return p.togli ? Azione::FineAnnullata : Azione::Fine;
    if (c.nome == "togli-linea") return Azione::TogliLinea;
    if (c.nome == "togli-corsa-linea") return p.versione ? Azione::TogliVersione : Azione::TogliCorsa;
    return p.togli ? Azione::LottoTolto : Azione::Lotto;
}
bool con_ingresso(Azione a) {
    return a == Azione::NuovaLinea || a == Azione::NuovaCorsa || a == Azione::Cambia || a == Azione::CorreggiVersione || a == Azione::CorreggiCorsa ||
           a == Azione::CorreggiLinea || a == Azione::Lotto;
}

}  // namespace

Risultato esegui_linea(const DefinizioneComando& comando, const Parametri& par) {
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
    // I valori dopo la password, prima di aprire la cassaforte.
    std::vector<std::string> righe;
    if (con_ingresso(azione))
        righe = righe_dall_ingresso("Scrivi i valori, una riga per valore (es. \"nome: La linea delle 6.03\", \"fermata: 06:03 / F-STAZIONE\", \"orario: F-STAZIONE "
                                    "06:01\"); una riga vuota per finire.\n");
    const Visibilita mostrate = accesso::classi_chieste(par);   // quello che l'uscita mostra, anche nella voce del registro
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome, mostrate, std::string("anteprima delle linee (") + nome_azione(azione) + ")", accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Calcolo c = calcola(azione, leggi_pacchetto(CartellaSuDisco(cartella), &v), par, righe, mostrate);   // la voce e' gia' scritta (apri)
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita(comando, par, c, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Calcolo> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola(azione, vecchia, par, righe, accesso::kNessunaClasse);   // un rifiuto non lascia nessuna voce
        return std::make_pair(calcolo->nuova, calcolo->nota);
    }, mostrate);
    return uscita(comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

LineaSu linea_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe, bool anteprima) {
    const Calcolo c = calcola(azione_di(comando, par), vecchia, par, righe, anteprima ? accesso::classi_chieste(par) : accesso::kNessunaClasse);
    cassaforte::Riepilogo r;
    return {c.nuova, uscita(comando, par, c, !anteprima, r, 0, {})};
}

// --- L'elenco (kzero linee) -----------------------------------------------------------------------------------------------------------------------

Risultato esegui_linee(const DefinizioneComando& comando, const Parametri& par) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando.nome, "elenco delle linee");
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " + par.argomenti.at(0) + ").");
    return linee_su(comando, par, std::move(lc));
}

Risultato linee_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const LineRegister& r = p.line_register;
    const kzero::Index idx(p);
    const DateRange pk = p.manifest.period;
    if (!par.linea.empty() && !r.line(par.linea)) non_trovata("La linea '" + par.linea + "' non c'e' nel registro");
    if (!par.lotto.empty() && !r.lot(par.lotto)) non_trovata("Il lotto '" + par.lotto + "' non c'e' nel registro");
    std::vector<const ServiceLine*> linee;
    for (const ServiceLine& l : r.lines)
        if ((par.contratto.empty() || l.contract.code == par.contratto) && (par.linea.empty() || l.code == par.linea) &&
            (par.lotto.empty() || (l.lot && l.lot->code == par.lotto)))
            linee.push_back(&l);
    // Lo stato di una linea, senza la data di oggi (il programma non usa l'orologio): senza corse, o se gira nel periodo del pacchetto.
    const auto stato = [&](const ServiceLine& l) -> std::string {
        if (!ha_versioni(r, l.code)) return "senza_corse";
        for (const LineTrip& t : r.trips)
            for (const LineTripVersion& v : t.versions)
                if (v.does(l.code) && kzero::line_version_days(v, pk, idx) > 0) return "gira";
        return "non_gira_nel_periodo";
    };
    struct Riga {
        const LineTrip* t;
        const LineTripVersion* v;
        const kzero::LinePart* pezzo;
    };
    const auto corse = [&](const ServiceLine& l) {
        std::vector<Riga> v;
        for (const LineTrip& t : r.trips)
            for (const LineTripVersion* x : kzero::line_versions_by_date(t))
                for (const kzero::LinePart& q : x->lines)
                    if (q.line.code == l.code) v.push_back({&t, x, &q});
        return v;
    };
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["periodo"] = periodo_json(pk);
        Json lj = Json::array();
        for (const kzero::LineLot& x : r.lots) {
            if ((!par.contratto.empty() && x.contract.code != par.contratto) || (!par.lotto.empty() && x.code != par.lotto)) continue;
            Json sue = Json::array();
            for (const ServiceLine& l : r.lines)
                if (l.lot && l.lot->code == x.code) sue.push_back(l.code);
            lj.push_back({{"codice", x.code}, {"nome", x.name.empty() ? Json(nullptr) : Json(x.name)}, {"contratto", x.contract.code}, {"linee", sue}});
        }
        j["lotti"] = lj;
        const auto km_json = [](const kzero::LineKm& k) {
            return Json{{"km", k.from == kzero::LineKm::From::NotWritten ? Json(nullptr) : Json(kzero::righe::tre_decimali(k.km))},
                        {"da", k.from == kzero::LineKm::From::Total ? "totale" : k.from == kzero::LineKm::From::Rows ? "righe" : "non_scritti"}};
        };
        const auto punto = [](const std::optional<kzero::LinePoint>& q) {
            return q ? Json{{"luogo", q->place}, {"volta", q->occurrence ? Json(q->occurrence) : Json(nullptr)}} : Json(nullptr);
        };
        Json sj = Json::array();
        for (const ServiceLine* l : linee) {
            Json cj = Json::array();
            for (const Riga& x : corse(*l)) {
                Json g = Json::array();
                for (int i = 0; i < 7; ++i)
                    if (x.v->days.has(static_cast<kzero::Weekday>(i))) g.push_back(kGiorni[i]);
                Json altre = Json::array();
                for (const kzero::LinePart& q : x.v->lines)
                    if (q.line.code != l->code) altre.push_back(q.line.code);
                cj.push_back({{"corsa", x.t->code}, {"nome", x.t->name}, {"versione", x.v->number}, {"dal", data(x.v->valid.from)}, {"al", data(x.v->valid.to)},
                              {"giorni", g}, {"calendario_base", x.v->base}, {"giornate_nel_periodo", kzero::line_version_days(*x.v, pk, idx)},
                              {"da", punto(x.pezzo->from)}, {"a", punto(x.pezzo->to)}, {"altre_linee", altre},
                              {"partenza", {{"luogo", x.v->stops.front().place}, {"ora", ora_testo(x.v->stops.front().leaves())}}},
                              {"arrivo", {{"luogo", x.v->stops.back().place}, {"ora", ora_testo(x.v->stops.back().time)}}},
                              {"km_pieni", km_json(kzero::line_loaded_km(*x.v))}, {"km_vuoti", km_json(kzero::line_empty_km(*x.v))}, {"elemento", x.v->trip}});
            }
            Json e = Json::array();
            for (const kzero::ExternalCode& q : l->external) e.push_back({{"sistema", q.system}, {"tipo", q.type}, {"codice", q.code}});
            sj.push_back({{"codice", l->code}, {"nome", l->name}, {"contratto", l->contract.code}, {"lotto", l->lot ? Json(l->lot->code) : Json(nullptr)}, {"codici_esterni", e},
                          {"stato", stato(*l)},
                          {"fine", l->end ? Json{{"dal", data(l->end->from)}, {"decisa_da", l->end->by == kzero::LineEndBy::Company ? "azienda" : "committente"},
                                                 {"riferimento", l->end->mark.mark.reference}}
                                          : Json(nullptr)},
                          {"corse", cj}});
        }
        j["linee"] = sj;
        Json av = Json::array();
        for (const kzero::Problem& x : lc.avvisi) {
            const accesso::AvvisoMostrato a = accesso::mostra(x);
            av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
        }
        j["avvisi"] = av;
        return {testo_json(j), 0};
    }
    std::string t;
    const auto riga_linea = [&](const ServiceLine& l) {
        const std::string s = stato(l);
        t += "Linea " + l.code + " (" + l.name + "), contratto " + l.contract.code + ": " +
             (s == "gira" ? "gira nel periodo del pacchetto" : s == "senza_corse" ? "senza corse" : "non gira nel periodo del pacchetto");
        if (l.end) t += "; finisce dal " + data(l.end->from) + ", decisa " + (l.end->by == kzero::LineEndBy::Company ? "dall'azienda" : "dal committente");
        t += ".\n";
        for (const kzero::ExternalCode& q : l.external) t += "  Codice del committente: " + q.system + ", " + q.type + " " + q.code + ".\n";
        for (const Riga& x : corse(l)) {
            const kzero::LineStop& a = x.v->stops.front();
            const kzero::LineStop& b = x.v->stops.back();
            t += "  Corsa " + x.t->code + " (" + x.t->name + "), versione " + std::to_string(x.v->number) + ", " + periodo(x.v->valid) + ", " + giorni_testo(x.v->days) +
                 " (" + x.v->base + "): " + ora_testo(a.leaves()) + " " + a.place + " - " + ora_testo(b.time) + " " + b.place;
            if (x.pezzo->from) {
                const auto nome = [](const kzero::LinePoint& q) { return q.place + (q.occurrence ? "/" + std::to_string(q.occurrence) : std::string()); };
                std::vector<std::string> altre;
                for (const kzero::LinePart& q : x.v->lines)
                    if (q.line.code != l.code) altre.push_back(q.line.code);
                t += "; il suo pezzo e' da " + nome(*x.pezzo->from) + " a " + nome(*x.pezzo->to) + ", il resto e' di " + elenco_di(altre);
            }
            t += "; km pieni " + km_testo(kzero::line_loaded_km(*x.v)) + ", km vuoti " + km_testo(kzero::line_empty_km(*x.v)) + ".\n";
        }
    };
    if (r.lines.empty() && r.lots.empty()) t += "Il registro delle linee e' vuoto (linee.json): kzero nuova-linea scrive la prima.\n";
    for (const kzero::LineLot& x : r.lots) {
        if ((!par.contratto.empty() && x.contract.code != par.contratto) || (!par.lotto.empty() && x.code != par.lotto)) continue;
        std::vector<const ServiceLine*> sue;
        for (const ServiceLine* l : linee)
            if (l->lot && l->lot->code == x.code) sue.push_back(l);
        if (!par.linea.empty() && sue.empty()) continue;
        t += "Lotto " + x.code + (x.name.empty() ? "" : " (" + x.name + ")") + ", contratto " + x.contract.code + (sue.empty() ? ": nessuna linea.\n" : ":\n");
        for (const ServiceLine* l : sue) riga_linea(*l);
    }
    bool titolo = false;
    for (const ServiceLine* l : linee) {
        if (l->lot && r.lot(l->lot->code)) continue;
        if (!titolo && !r.lots.empty()) t += "Fuori dai lotti:\n";
        titolo = true;
        riga_linea(*l);
    }
    for (const kzero::Problem& x : lc.avvisi) {
        const accesso::AvvisoMostrato a = accesso::mostra(x);
        t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    }
    return {t, 0};
}

}  // namespace kzero::api
