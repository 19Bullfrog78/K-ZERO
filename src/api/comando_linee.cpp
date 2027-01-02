// K-Zero API - le linee (K-045): kzero nuova-linea, nuova-corsa-linea, cambia-corsa-linea, correggi-corsa-linea, correggi-linea, fine-linee,
// togli-linea, togli-corsa-linea e lotto-linee, e i cambi temporanei di una corsa (K-046): nuova-deviazione, correggi-deviazione, chiudi-deviazione,
// togli-deviazione, interrompi-corse, correggi-interruzione, chiudi-interruzione, togli-interruzione, aggiungi-date-corsa e togli-date-corsa (scrivono
// linee.json e gli elementi che ne nascono; uscita "linea"); kzero linee (l'elenco, legge soltanto; uscita "elenco_linee").
//
// Le regole stanno nel nucleo (linee.hpp). Come i comandi delle schede della ditta: solo un pacchetto chiuso, i permessi dei dati personali e
// particolari, i valori sull'ingresso standard, --riferimento e --data obbligatori, anteprima senza --scrivi. In piu':
// - i giorni prima della data di un cambio non cambiano mai; niente si corregge, si taglia o si sposta da solo;
// - quando una corsa cambia, per sempre o per un po', i turni che la facevano la seguono con lo stesso comando (K-049, turni_seguono.hpp); un errore nato da li' ferma il comando.
//   Blocchi, modo delle corse e assegnazioni del singolo giorno no: l'uscita dice cosa guardare;
// - prima di scrivere si confrontano gli errori di kzero controlla prima e dopo: "correggi" e "togli" con un errore nuovo nei dati si fermano;
//   gli altri lo dicono. Gli errori del piano (gli orari di lavoro) si dicono sempre e non fermano mai: l'orario lo decide il committente;
// - i problemi si mostrano con la regola di kzero controlla (problemi_mostrati.hpp) e le opzioni del comando, anche in un rifiuto (K-046: anche un
//   rifiuto con --scrivi lascia la sua voce nel registro degli accessi);
// - una regola sola per ridare una fine tagliata (ridai_la_fine).
#include <algorithm>
#include <filesystem>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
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
#include "linee.hpp"
#include "linee_a_mano.hpp"
#include "linee_scrittura.hpp"
#include "preavvisi_testi.hpp"
#include "problemi_mostrati.hpp"
#include "orari_attorno.hpp"
#include "problemi_nuovi.hpp"
#include "righe_campi.hpp"
#include "ristampa.hpp"
#include "ritorni.hpp"
#include "salti_mezzo.hpp"
#include "segni_corse.hpp"
#include "schede_scrittura.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_scrittura.hpp"
#include "turni_seguono.hpp"
#include "turno_giorni.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
using kzero::Code;
using kzero::Day;
using kzero::DateRange;
using kzero::LineDeviation;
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

enum class Azione { NuovaLinea, NuovaCorsa, Cambia, CorreggiVersione, CorreggiCorsa, CorreggiLinea, Fine, FineAnnullata, TogliLinea, TogliVersione, TogliCorsa, Lotto, LottoTolto,
                    DeviazioneNuova, DeviazioneCorretta, DeviazioneChiusa, DeviazioneRiaperta, DeviazioneTolta, InterruzioneScritta, InterruzioneCorretta,
                    InterruzioneChiusa, InterruzioneRiaperta, InterruzioneTolta, DateAggiunte, DateTolte };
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
        case Azione::DeviazioneNuova: return "deviazione_nuova";
        case Azione::DeviazioneCorretta: return "deviazione_corretta";
        case Azione::DeviazioneChiusa: return "deviazione_chiusa";
        case Azione::DeviazioneRiaperta: return "deviazione_riaperta";
        case Azione::DeviazioneTolta: return "deviazione_tolta";
        case Azione::InterruzioneScritta: return "interruzione_scritta";
        case Azione::InterruzioneCorretta: return "interruzione_corretta";
        case Azione::InterruzioneChiusa: return "interruzione_chiusa";
        case Azione::InterruzioneRiaperta: return "interruzione_riaperta";
        case Azione::InterruzioneTolta: return "interruzione_tolta";
        case Azione::DateAggiunte: return "date_aggiunte";
        case Azione::DateTolte: return "date_tolte";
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
struct Aperto {              // un periodo che puo' non avere la fine
    Day dal = 0;
    std::optional<Day> al;
};
struct DeviazioneToccata {
    Code corsa;
    int numero = 0, versione = 0;
    const char* stato = "";
    std::optional<Aperto> prima, dopo;
    Code elemento;
};
struct InterruzioneToccata {
    Code corsa;
    const char* stato = "";
    std::optional<Aperto> prima, dopo;
    kzero::LineStopBy chi = kzero::LineStopBy::Client;
    std::string motivo;
};
struct DataToccata {
    Code corsa;
    Day data = 0;
    const char* stato = "";
    int versione = 0, deviazione = 0;   // con quale contenuto gira (deviazione 0: il percorso della versione; versione 0: nessuna)
};
struct Saltata {             // una corsa di un gruppo che l'interruzione non tocca
    Code corsa;
    const char* perche = "";                // non_gira, gia_ferma
    std::optional<Aperto> interruzione;     // quella che la ferma gia'
};
struct DaVedere { std::string cosa, elemento, corsa, corsa_nuova, dove, messaggio; };   // un turno, un blocco, un'assegnazione, un modo

struct Uscita {
    Azione azione = Azione::NuovaLinea;
    std::string titolo;                      // la prima riga del testo
    std::vector<Code> linee;
    Code corsa, lotto;
    int versione = 0, deviazione = 0;
    std::vector<std::string> cosa;
    std::vector<VersioneToccata> versioni;
    std::vector<DeviazioneToccata> deviazioni;
    std::vector<InterruzioneToccata> interruzioni;
    std::vector<DataToccata> date;
    std::vector<Saltata> saltate;
    ritorni::Esito ritorno;                  // K-048: che cosa torna e che cosa no
    ritorni::DaFare da_fare;                 // le corse che si devono fare e che nessuno fa, prima di tutto il resto, con i passi
    std::vector<std::string> lasciarli;      // togli-interruzione: come lasciare annullati i giorni gia' passati che tornerebbero
    seguono::Esito seguono;                  // K-049: i turni che seguono la corsa
    std::vector<std::vector<attorno::Orari>> orari;   // e quello che cambia attorno alla corsa, per ogni voce
    ristampa::Esito ristampa;                // i fogli che non valgono piu', chi fa quei turni, le corse che tornano
    Giornate cambiate;                       // tutte le giornate in cui qualcosa cambia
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
std::string periodo_aperto(Day dal, const std::optional<Day>& al) { return al ? periodo({dal, *al}) : "dal " + data(dal) + ", aperta"; }
std::string periodo_aperto(const Aperto& x) { return periodo_aperto(x.dal, x.al); }
std::string nome_deviazione(const LineDeviation& d) { return "la deviazione " + std::to_string(d.number) + " (" + periodo_aperto(d.from, d.to) + ")"; }
// Il numero di una versione nuova: mai uno gia' dato, nemmeno di una tolta.
int numero_nuovo(const LineRegister& r, const LineTrip& t) {
    int n = 0;
    for (const LineTripVersion& v : t.versions) n = std::max(n, v.number);
    for (const kzero::RemovedLine& x : r.removed)
        if (x.code == t.code)
            for (int k : x.versions) n = std::max(n, k);
    return n + 1;
}
int numero_deviazione(const LineRegister& r, const LineTrip& t) {
    int n = 0;
    for (const LineDeviation& d : t.deviations) n = std::max(n, d.number);
    for (const kzero::RemovedLine& x : r.removed)
        if (x.code == t.code)
            for (int k : x.deviations) n = std::max(n, k);
    return n + 1;
}
const char* chi_testo(kzero::LineStopBy b) {
    return b == kzero::LineStopBy::Company ? "dall'azienda" : b == kzero::LineStopBy::External ? "da una causa esterna" : "dal committente";
}
const char* chi_codice(kzero::LineStopBy b) {
    return b == kzero::LineStopBy::Company ? "azienda" : b == kzero::LineStopBy::External ? "causa_esterna" : "committente";
}
std::string nome_interruzione(const kzero::LineInterruption& i) {
    return "l'interruzione " + periodo_aperto(i.from, i.to) + " (decisa " + chi_testo(i.by) + ", " + i.reason + (i.to_reorganize ? ", da riorganizzare" : "") + ")";
}
bool ha_versioni(const LineRegister& r, const Code& linea) {
    return std::any_of(r.trips.begin(), r.trips.end(), [&](const LineTrip& t) {
        return std::any_of(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& v) { return v.does(linea); });
    });
}

// Il primo giorno in cui finisce una delle linee della versione. Per una versione tagliata e' il giorno della fine che l'ha tagliata: la versione
// finisce il giorno prima, e nessuna sua linea puo' finire prima di cosi'.
std::optional<Day> prima_fine(const LineRegister& r, const LineTripVersion& v) { return kzero::line_first_end(r, v); }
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

void aggiungi_giorno(Giornate& g, Day d, bool di_fila) {
    ++g.quante;
    if (di_fila && !g.periodi.empty()) g.periodi.back().to = d;
    else g.periodi.push_back({d, d});
}

// Una corsa in un registro, per i conti giorno per giorno: cosa fa ogni giorno (kzero::LineDays, dopo deviazioni, interruzioni e date aggiunte).
class CorsaNeiGiorni {
public:
    CorsaNeiGiorni(const LineRegister& r, const LineTrip& t, const kzero::Index& idx) : t_(t), giorni_(t, idx) {
        for (const LineTripVersion& v : t.versions) {
            cosa_[{v.number, 0}] = impronta(r, t, v);
            chiave_ += "|v" + std::to_string(v.number) + periodo(v.valid) + v.base + giorni_testo(v.days) + cosa_[{v.number, 0}];
            for (const LineDeviation* d : kzero::line_deviations_of(t, v.number)) {
                const LineTripVersion x = kzero::line_deviation_as_version(v, *d);
                cosa_[{v.number, d->number}] = impronta(r, t, x);
                chiave_ += "|d" + std::to_string(d->number) + periodo(x.valid) + giorni_testo(x.days) + cosa_[{v.number, d->number}];
            }
        }
        for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(t)) chiave_ += "|i" + periodo_aperto(i->from, i->to);
        for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t)) chiave_ += "|a" + data(e->date);
    }
    // Quello che fa quel giorno (nullptr: non gira).
    const std::string* on(Day d) const {
        const kzero::LineDay x = giorni_.on(d);
        return x.runs() ? &cosa_.at({x.version->number, x.deviation ? x.deviation->number : 0}) : nullptr;
    }
    std::optional<DateRange> periodo_di_tutte() const { return kzero::line_trip_range(t_); }
    const std::string& chiave() const { return chiave_; }   // uguale: gli stessi giorni con lo stesso contenuto

private:
    const LineTrip& t_;
    kzero::LineDays giorni_;
    std::map<std::pair<int, int>, std::string> cosa_;       // versione e deviazione (0: nessuna)
    std::string chiave_;
};

// Le giornate che cambiano, in periodi: un fine settimana in mezzo non li divide.
void in_periodi(const std::set<Day>& giorni, Giornate& g) {
    Day prima = 0;
    for (Day d : giorni) {
        aggiungi_giorno(g, d, g.quante > 0 && d - prima <= 3);
        prima = d;
    }
}

void giorno_per_giorno(const LineRegister& a, const LineRegister& b, const kzero::Index& ia, const kzero::Index& ib, Day data_del_comando, Uscita& u) {
    std::map<Code, std::pair<std::optional<CorsaNeiGiorni>, std::optional<CorsaNeiGiorni>>> corse;
    for (const LineTrip& t : a.trips) corse[t.code].first.emplace(a, t, ia);
    for (const LineTrip& t : b.trips) corse[t.code].second.emplace(b, t, ib);
    std::set<Day> tolte, passate, restano, cambiate;
    for (const auto& [codice, c] : corse) {
        const auto& [prima, dopo] = c;
        if (prima && dopo && prima->chiave() == dopo->chiave()) continue;
        std::optional<DateRange> tutto;
        for (const auto* x : {&prima, &dopo})
            if (const std::optional<DateRange> r = *x ? (*x)->periodo_di_tutte() : std::nullopt)
                tutto = tutto ? DateRange{std::min(tutto->from, r->from), std::max(tutto->to, r->to)} : *r;
        if (!tutto) continue;
        for (Day d = tutto->from; d <= tutto->to; ++d) {
            const std::string* x = prima ? prima->on(d) : nullptr;
            const std::string* y = dopo ? dopo->on(d) : nullptr;
            if (x && !y) tolte.insert(d);
            if (y) restano.insert(d);
            if (static_cast<bool>(x) == static_cast<bool>(y) && (!x || *x == *y)) continue;
            cambiate.insert(d);
            if (d < data_del_comando) passate.insert(d);
        }
    }
    in_periodi(cambiate, u.cambiate);
    Day precedente = 0;
    for (Day d : tolte) {   // un periodo si interrompe solo dove la corsa gira ancora
        const auto n = restano.lower_bound(precedente);
        aggiungi_giorno(u.tolte, d, u.tolte.quante > 0 && !(n != restano.end() && *n < d));
        precedente = d;
    }
    for (Day d : passate) aggiungi_giorno(u.passate, d, true);
}

// --- Chi usa la corsa: turni, blocchi, assegnazioni, modi. Il programma non li cambia: dice cosa fare. ---------------------------------------

// K-047: il consiglio guarda le versioni del turno che valgono nei giorni della corsa. Un turno con una versione sola, senza date ne' chiusura, si guarda sempre
// (com'era prima delle versioni): il suo calendario puo' non avere ancora i giorni nuovi.
bool sempre_uguale(const kzero::Shift& s) { return s.versions.size() == 1 && s.versions.front().when.empty() && !s.closing; }
const kzero::ShiftVersion* versione_del_giorno(const kzero::Shift& s, Day d, const kzero::Index& idx) {
    if (s.closed_on(d)) return nullptr;
    for (const kzero::ShiftVersion& v : s.versions)
        if (const kzero::Calendar* k = v.covers(d) ? idx.calendar(v.calendar.code) : nullptr; k && kzero::calendar_active(*k, d, idx)) return &v;
    return nullptr;
}
// Le versioni che hanno la corsa, ognuna con i suoi giorni tra quelli.
std::vector<std::pair<const kzero::ShiftVersion*, std::set<Day>>> versioni_con(const kzero::Shift& s, const Code& corsa, const std::set<Day>& giorni, const kzero::Index& idx) {
    std::vector<std::pair<const kzero::ShiftVersion*, std::set<Day>>> out;
    if (!kzero::shift_uses_trip(s, corsa)) return out;
    if (sempre_uguale(s)) return {{&s.versions.front(), giorni}};
    for (const kzero::ShiftVersion& v : s.versions)
        if (kzero::version_uses_trip(v, corsa)) out.push_back({&v, {}});
    for (Day d : giorni)
        if (const kzero::ShiftVersion* v = versione_del_giorno(s, d, idx))
            for (auto& [w, suoi] : out)
                if (w == v) suoi.insert(d);
    out.erase(std::remove_if(out.begin(), out.end(), [](const auto& x) { return x.second.empty(); }), out.end());
    return out;
}
std::string nome_turno(const kzero::Shift& s, const kzero::ShiftVersion& v) {
    return "turno " + s.code + (s.versions.size() > 1 ? " (versione " + std::to_string(v.number) + ")" : "");
}

std::string modo_da_scrivere(const kzero::CompanySettings& s, const kzero::ModeEntry& m, const Code& vecchia, const Code& nuova) {
    return std::string("la scelta \"") + (m.mode == kzero::TripModeKind::Out ? "out" : "tachigrafo") + "\" scritta per la corsa " + vecchia + " (aziende.json, modo_corse, azienda " +
           s.company.code + ") non vale per " + nuova + ": se serve, scriverla anche per lei";
}

// Quel giorno il turno ha la corsa? (Il turno di sempre: si', anche se il suo calendario quel giorno non c'e'.)
bool ha_la_corsa(const kzero::Shift& s, const Code& corsa, Day d, const kzero::Index& idx) { return !versioni_con(s, corsa, {d}, idx).empty(); }

// vecchia: la corsa (corse.json) che c'era; nuova: quella che la segue (vuota: nessuna); giorni: quelli in cui la vecchia non gira piu'. I turni che seguono la corsa nuova li cambia il
// comando (turni_seguono.hpp): qui solo quando non ne viene un'altra (la fine di una linea), e quello che resta da guardare a mano.
void chi_la_usa(const kzero::Package& p, const kzero::Index& idx, const Code& vecchia, const LineTripVersion* nuova, DateRange giorni, Uscita& u) {
    const kzero::Trip* corsa = idx.trip(vecchia);
    std::set<Day> suoi;   // i giorni in cui la corsa girava
    const kzero::Calendar* suo = corsa ? idx.calendar(corsa->calendar.code) : nullptr;
    for (Day d = giorni.from; d <= giorni.to; ++d)
        if (!suo || kzero::calendar_active(*suo, d, idx)) suoi.insert(d);
    if (!nuova)
        for (const kzero::Shift& s : p.shifts)
            for (const auto& [v, g] : versioni_con(s, vecchia, suoi, idx))
                for (const kzero::ShiftItem& it : v->items)
                    if (it.is_trip && it.trip.trip.code == vecchia)
                        u.da_vedere.push_back({"turno", s.code, vecchia, "", "", "nel " + nome_turno(s, *v) + " la corsa " + vecchia + " dal " + data(giorni.from) + " non gira piu': lasciarla scritta, serve ai giorni prima"});
    for (const kzero::Shift& s : p.shifts) {
        if (!kzero::shift_uses_trip(s, vecchia)) continue;
        std::vector<std::string> date;
        for (const kzero::DayAssignment& a : p.day_assignments)
            if (a.shift.code == s.code && a.date >= giorni.from && a.date <= giorni.to && ha_la_corsa(s, vecchia, a.date, idx)) date.push_back(data(a.date));
        if (!date.empty())
            u.da_vedere.push_back({"assegnazioni", s.code, vecchia, nuova ? nuova->trip : Code(), "",
                                   "il turno " + s.code + " ha assegnazioni del singolo giorno in cui la corsa " + vecchia + " non gira piu' (" + elenco_di(date) +
                                       "): controllare " + (nuova ? "persona e mezzo" : "che il turno ci sia ancora")});
    }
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
                    u.da_vedere.push_back({"modo_corse", s.company.code, vecchia, nuova->trip, "", modo_da_scrivere(s, m, vecchia, nuova->trip)});
}

// "2 giornate, dal ... al ..." di un elenco di giorni.
std::string giornate_di(const std::set<Day>& g) {
    return g.size() == 1 ? "il " + data(*g.begin()) : periodo({*g.begin(), *g.rbegin()}) + ", " + std::to_string(g.size()) + " giornate";
}

// Una deviazione: quello che resta da guardare a mano (i turni seguono, turni_seguono.hpp). x: la deviazione vista come una versione; giorni: quelli in cui la corsa la fa.
void chi_devia(const kzero::Package& p, const kzero::Index& idx, const Code& versione, const LineTripVersion& x, int numero, const std::set<Day>& giorni, Uscita& u) {
    for (const kzero::Shift& s : p.shifts) {
        std::vector<std::string> date;
        for (const kzero::DayAssignment& a : p.day_assignments)
            if (a.shift.code == s.code && giorni.count(a.date) && ha_la_corsa(s, versione, a.date, idx)) date.push_back(data(a.date));
        if (!date.empty())
            u.da_vedere.push_back({"assegnazioni", s.code, versione, x.trip, "",
                                   "il turno " + s.code + " ha assegnazioni del singolo giorno in cui la corsa fa la deviazione " + std::to_string(numero) + " (" + elenco_di(date) +
                                       "): controllare persona e mezzo"});
    }
    for (const kzero::Block& b : p.blocks) {
        const auto c_e = [&](const Code& c) { return std::any_of(b.trips.begin(), b.trips.end(), [&](const kzero::Ref& y) { return y.code == c; }); };
        if (c_e(versione) && !c_e(x.trip))
            u.da_vedere.push_back({"blocco", b.code, versione, x.trip, "", "nel blocco " + b.code + " aggiungi anche la corsa " + x.trip + ", senza togliere " + versione});
    }
    for (const kzero::CompanySettings& s : p.company_settings)
        if (s.trip_modes) {
            const auto quello = [&](const Code& c) {
                return std::find_if(s.trip_modes->by_trip.begin(), s.trip_modes->by_trip.end(), [&](const kzero::ModeEntry& m) { return m.trip && m.trip->code == c; });
            };
            if (const auto m = quello(versione); m != s.trip_modes->by_trip.end() && quello(x.trip) == s.trip_modes->by_trip.end())
                u.da_vedere.push_back({"modo_corse", s.company.code, versione, x.trip, "", modo_da_scrivere(s, *m, versione, x.trip)});
        }
}

// Per ogni corsa di corse.json, i giorni in cui girerebbe ma un'interruzione la ferma.
std::map<Code, std::set<Day>> ferme(const LineTrip& t, const kzero::Index& idx) {
    std::map<Code, std::set<Day>> m;
    const std::optional<DateRange> r = kzero::line_trip_range(t);
    const kzero::LineDays giorni(t, idx);
    for (Day d = r ? r->from : 1; r && d <= r->to; ++d)
        if (const kzero::LineDay x = giorni.on(d); x.would_run() && x.interruption) m[x.deviation ? x.deviation->trip : x.version->trip].insert(d);
    return m;
}
// K-048: un'interruzione scritta, cambiata o tolta: che cosa succede nei turni che hanno quella corsa. Il turno non si cambia: la corsa annullata ci resta, e si vede. Dal piano del
// pacchetto nuovo, giorno per giorno: quello che e' uguale in piu' giorni si dice una volta sola.
class NeiTurni {
public:
    NeiTurni(const Lettura& nuova, const Visibilita& vista) : piano_(nuova.pacchetto), vista_(vista) {}

    void guarda(Day d, const std::set<Code>& ferme) {
        for (const kzero::ShiftDay& sd : piano_.day(d)) {
            for (const kzero::PlannedItem& i : sd.items) {
                if (!i.trip) continue;
                if (i.cancelled && ferme.count(i.trip->code)) annullata(sd, i, d);
            }
        }
    }
    void scrivi(Uscita& u) const {
        for (const auto& [k, v] : dette_) u.da_vedere.push_back({"turno", std::get<0>(k), std::get<2>(k), "", "", giornate_di(v.second) + ": " + std::get<3>(k) + (v.first ? v.first(v.second) : "")});
    }

private:
    // comandi: quelli pronti, che dipendono da tutti i giorni della riga.
    void dice(const kzero::ShiftDay& sd, const Code& corsa, int ordine, const std::string& cosa, Day d, std::function<std::string(const std::set<Day>&)> comandi = {}) {
        auto& x = dette_[{sd.shift->code, ordine, corsa, cosa, comandi ? sd.version->number : 0}];
        x.first = std::move(comandi);
        x.second.insert(d);
    }
    void annullata(const kzero::ShiftDay& sd, const kzero::PlannedItem& i, Day d) {
        using S = kzero::CancelState;
        const Code &t = sd.shift->code, &c = i.trip->code;
        const std::string quale = "nel turno " + t + " la corsa " + c + " delle " + ora_testo(i.usual_start);
        const S s = i.cancelled->state;
        dice(sd, c, 1,
             s == S::Confirmed      ? quale + " NON SI FA: resta nel turno, " + (i.choices.view == kzero::CancelledView::Removed ? "con una riga in testa" : "al suo posto") +
                                     (sd.stays_home ? "" : sd.later_start.moved() || sd.later_end.moved() ? "" : ", con l'orario solito")
             : s == S::ToReorganize ? quale + " e' DA RIORGANIZZARE: resta ferma, e nessuno la fa"
                                    : quale + " risulta annullata senza conferma: chi lo fa si presenta comunque",
             d);
        if (sd.stays_home) {
            std::vector<std::string> saltate;
            for (const kzero::PlannedItem& x : sd.items)
                if (x.skipped) saltate.push_back(kzero::item_words(*x.item, x.usual_start));
            dice(sd, c, 2, "nel turno " + t + " non resta nessuna corsa: chi lo fa non viene, e se la corsa torna " + annullate::chi_lo_fa(sd.shift->role) + " non c'e'" + (saltate.empty() ? "" : ". Quel giorno non si fanno: " + elenco_di(saltate)) +
                              ". Per farlo venire lo stesso: kzero correggi-interruzione --corse " + i.cancelled->line->code + " --dal " + data(i.cancelled->interruption->from) + ", con \"senza corse: viene\"", d);
            return;
        }
        const Json j = annullate::turno_json(sd, vista_.personali);
        if (annullate::viene_a_disposizione(j))
            dice(sd, c, 2, "nel turno " + t + " non resta nessuna corsa: chi lo fa viene lo stesso, all'ora solita, a disposizione", d);
        if (!j.at("senza_corse").is_null() && !j.at("senza_corse").at("perche_viene").is_null())
            dice(sd, c, 2, "nel turno " + t + " non resta nessuna corsa, ma chi lo fa viene lo stesso: " + j.at("senza_corse").at("perche_viene").get<std::string>(), d);
        for (const bool inizio : {true, false}) {
            const kzero::LaterEnd& e = inizio ? sd.later_start : sd.later_end;
            if (!e.asked) continue;
            const std::string dove = inizio ? "comincia" : "finisce";
            if (e.moved())
                dice(sd, c, 3, "chi fa il turno " + t + " " + dove + " alle " + ora_testo(inizio ? sd.start : sd.end) + " invece delle " + ora_testo(inizio ? sd.usual_start : sd.usual_end) +
                                   ": se la corsa torna, " + annullate::chi_lo_fa(sd.shift->role) + " non c'e'", d);
            else
                dice(sd, c, 3, "chi fa il turno " + t + " " + dove + " all'ora solita: " + j.at(inizio ? "inizio" : "fine").at("perche_solito").get<std::string>(), d,
                     e.why == kzero::WhyUsual::Place ? per_quei_giorni(sd, e, inizio) : nullptr);
        }
        attaccate(sd, i, d);
    }
    // Il luogo non torna: il comando pronto per quei giorni, con le ore e i km da riempire (non si sanno i tempi di strada).
    std::function<std::string(const std::set<Day>&)> per_quei_giorni(const kzero::ShiftDay& sd, const kzero::LaterEnd& e, bool inizio) const {
        std::vector<std::string> righe;
        const kzero::ShiftVersion& v = *sd.version;
        for (std::size_t k = 0; k < sd.items.size(); ++k) {   // le attivita' vere prima (o dopo) delle cose annullate
            const kzero::PlannedItem& x = sd.items[inizio ? k : sd.items.size() - 1 - k];
            if (x.trip || x.cancelled) break;
            for (std::size_t q = 0; q < v.items.size(); ++q)
                if (&v.items[q] == x.item) righe.push_back("orario: " + turni::come_si_indica(v.items, q, piano_.index()) + " / HH:MM-HH:MM");
        }
        std::string tipo = "TIPO";   // il viaggio a vuoto, come lo chiama l'azienda
        if (const kzero::CompanySettings* s = piano_.index().settings(sd.shift->company.code))
            for (const kzero::ActivityType& a : s->activities)
                if (tipo == "TIPO" && a.uses_vehicle && a.time && *a.time == kzero::TimeCategory::Driving) tipo = a.code;
        righe.push_back("aggiungi attivita: " + tipo + " / " + e.from + " / verso " + e.to + " / HH:MM-HH:MM / km vuoti N");
        return [this, righe, inizio, turno = sd.shift->code](const std::set<Day>& giorni) {
            return std::string(". Per farlo ") + (inizio ? "cominciare dopo" : "finire prima") + " si scrive il viaggio che manca, con le ore e i km: " +
                   turno_giorni::cambia(piano_, turno, giorni, righe, true);
        };
    }
    // Un viaggio a vuoto o un'attesa che c'erano per la corsa annullata, senza "serve a": si farebbero lo stesso. Il comando con la riga intera.
    void attaccate(const kzero::ShiftDay& sd, const kzero::PlannedItem& c, Day d) {
        const kzero::ShiftVersion& v = *sd.version;
        std::vector<const kzero::PlannedItem*> in_ordine;
        for (const kzero::PlannedItem& x : sd.items) in_ordine.push_back(&x);
        std::stable_sort(in_ordine.begin(), in_ordine.end(), [](const auto* a, const auto* b) { return a->usual_start < b->usual_start; });
        const std::size_t qui = static_cast<std::size_t>(std::find(in_ordine.begin(), in_ordine.end(), &c) - in_ordine.begin());
        for (const bool prima : {true, false}) {
            if (prima ? qui == 0 : qui + 1 >= in_ordine.size()) continue;
            const kzero::PlannedItem& x = *in_ordine[prima ? qui - 1 : qui + 1];
            if (x.trip || x.cancelled || !x.item->activity.serves.empty()) continue;
            const Code &suo = prima ? kzero::start_place(c) : kzero::end_place(c);
            const kzero::ShiftActivity& a = x.item->activity;
            const bool viaggio = a.to_place && x.uses_vehicle && (prima ? a.to_place->code : a.place.code) == suo;
            const bool attesa = !a.to_place && a.place.code == suo && a.place.code != v.start_place.code && a.place.code != v.end_place.code;
            if (!viaggio && !attesa) continue;
            const kzero::PlannedItem* oltre = prima ? (qui >= 2 ? in_ordine[qui - 2] : nullptr) : (qui + 2 < in_ordine.size() ? in_ordine[qui + 2] : nullptr);
            const bool anche_a_lei = oltre && oltre->trip && oltre->real() && (prima ? kzero::end_place(*oltre) == a.place.code : kzero::start_place(*oltre) == kzero::end_place(x));
            const std::string cosa = kzero::item_words(*x.item, x.usual_start) + " del turno " + sd.shift->code + " si fa" + (prima ? " prima" : " dopo") + " la corsa " + c.trip->code + " annullata, e resta";
            if (anche_a_lei) {
                dice(sd, c.trip->code, 4, cosa + ": serve anche alla corsa " + oltre->trip->code + ", che si fa. Da guardare a mano: il mezzo non parte piu' da dove finiva la corsa annullata", d);
                continue;
            }
            for (std::size_t q = 0; q < v.items.size(); ++q)
                if (&v.items[q] == x.item) {
                    kzero::ShiftActivity nuova = a;
                    nuova.serves.push_back({c.trip->code, {}});
                    dice(sd, c.trip->code, 4, cosa + ": " + annullate::chi_lo_fa(sd.shift->role) + " la fa per niente. Se serve solo a quella corsa: kzero correggi-turno --turno " + sd.shift->code + " --versione " + std::to_string(v.number) +
                                                  ", con \"sostituisci " + turni::come_si_indica(v.items, q, piano_.index()) + ": " + turni::riga_dell_attivita(nuova) + "\"", d);
                }
        }
    }

    kzero::Planner piano_;
    Visibilita vista_;
    std::map<std::tuple<Code, int, Code, std::string, int>, std::pair<std::function<std::string(const std::set<Day>&)>, std::set<Day>>> dette_;   // turno, ordine, corsa, testo; la versione, se ci sono dei comandi
};
void chi_ha_le_annullate(const Lettura& vecchia, const Lettura& nuova, const Visibilita& vista, Uscita& u) {
    const kzero::DateRange periodo = nuova.pacchetto.manifest.period;
    const kzero::Index a(vecchia.pacchetto), b(nuova.pacchetto);
    std::map<Day, std::set<Code>> giorni;   // ferme adesso; quelle che tornano le dice ristampa.hpp
    for (const LineTrip& t : nuova.pacchetto.line_register.trips) {
        const LineTrip* era = vecchia.pacchetto.line_register.trip(t.code);
        if (!era || (era->interruptions.empty() && t.interruptions.empty())) continue;
        const std::map<Code, std::set<Day>> prima = ferme(*era, a), dopo = ferme(t, b);
        for (const auto& [c, g] : dopo)
            for (Day d : g)
                if (const auto i = prima.find(c); d >= periodo.from && d <= periodo.to && (i == prima.end() || !i->second.count(d))) giorni[d].insert(c);
        // Le stesse ferme di prima, ma con un'altra scelta, la conferma o l'allarme: si ridicono.
        for (const kzero::LineInterruption& i : t.interruptions) {
            const auto uguale = std::find_if(era->interruptions.begin(), era->interruptions.end(), [&](const kzero::LineInterruption& x) { return x.covers(i.from); });   // la stessa, o quella di cui resta un pezzo
            if (uguale != era->interruptions.end() && uguale->choices == i.choices && uguale->confirmation.has_value() == i.confirmation.has_value() && uguale->to_reorganize.has_value() == i.to_reorganize.has_value())
                continue;
            for (const auto& [c, g] : dopo)
                for (Day d : g)
                    if (i.covers(d) && d >= periodo.from && d <= periodo.to) giorni[d].insert(c);
        }
    }
    if (giorni.empty()) return;
    NeiTurni n(nuova, vista);
    for (const auto& [d, x] : giorni) n.guarda(d, x);
    n.scrivi(u);
}
// Una data aggiunta (o tolta): un turno che ha quella corsa ma quel giorno non c'e', o nessun turno.
void chi_quel_giorno(const kzero::Package& p, const kzero::Index& idx, const Code& corsa, Day d, bool aggiunta, Uscita& u) {
    bool uno = false;
    for (const kzero::Shift& s : p.shifts) {
        // Le versioni che hanno la corsa e che valgono in quel periodo (le date, senza guardare i giorni della settimana ne' il calendario).
        const kzero::ShiftVersion* sua = nullptr;
        for (const kzero::ShiftVersion& v : s.versions)
            if (!sua && kzero::version_uses_trip(v, corsa) && kzero::version_dates_in(s, v, {d, d})) sua = &v;
        if (!sua) continue;
        uno = true;
        const kzero::ShiftVersion* del_giorno = versione_del_giorno(s, d, idx);
        if (aggiunta && !sempre_uguale(s) && (!del_giorno || !kzero::version_uses_trip(*del_giorno, corsa)))
            u.da_vedere.push_back({"turno", s.code, corsa, "", "",
                                   "il " + data(d) + " il turno " + s.code + (del_giorno ? " fa la versione " + std::to_string(del_giorno->number) + ", che non ha la corsa " + corsa
                                                                                        : ", che ha la corsa " + corsa + " nella versione " + std::to_string(sua->number) + ", non c'e'") +
                                       ": cambiarlo per quel giorno (kzero cambia-turno), o mettere la corsa in un turno di quel giorno"});
        if (aggiunta && sempre_uguale(s) && !del_giorno)
            u.da_vedere.push_back({"turno", s.code, corsa, "", "",
                                   "il " + data(d) + " il turno " + s.code + ", che ha la corsa " + corsa + ", non c'e' (calendario " + sua->calendar.code +
                                       "): aggiungere quel giorno al suo calendario, o mettere la corsa in un turno di quel giorno"});
        if (std::any_of(p.day_assignments.begin(), p.day_assignments.end(), [&](const kzero::DayAssignment& a) { return a.shift.code == s.code && a.date == d; }))
            u.da_vedere.push_back({"assegnazioni", s.code, corsa, "", "",
                                   "il turno " + s.code + " ha un'assegnazione del singolo giorno il " + data(d) + ", in cui la corsa " + corsa + (aggiunta ? " adesso c'e'" : " non c'e' piu'") +
                                       ": controllarla"});
    }
    if (aggiunta && !uno) u.informazioni.push_back("Nessun turno ha la corsa " + corsa + ": il " + data(d) + " non la fa nessuno finche' non la si mette in un turno.");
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
    for (const LineTrip& t : r.trips)
        for (const LineDeviation& d : t.deviations) {
            x.corse.insert(d.trip);
            x.calendari.insert(d.calendar);
        }
    return x;
}
// seguono: le corse nei turni le sistema il comando (turni_seguono.hpp).
std::vector<std::string> usati(const kzero::Package& p, const CheSeNeVa& via, const CheSeNeVa& nostri, bool seguono) {
    std::vector<std::string> out;
    const auto usa = [&](const std::set<Code>& quali, const Code& c, const char* cosa, const std::string& chi) {
        if (!quali.count(c)) return;
        const std::string m = std::string(cosa) + " " + c + " e' usat" + (cosa[1] == 'a' ? "a" : "o") + " " + chi;
        if (std::find(out.begin(), out.end(), m) == out.end()) out.push_back(m);
    };
    for (const kzero::Shift& s : p.shifts)   // K-047: tutte le versioni, anche quelle finite: servono ai giorni gia' fatti
        for (const kzero::ShiftVersion& v : s.versions) {
            usa(via.calendari, v.calendar.code, "il calendario", "dal " + nome_turno(s, v));
            for (const kzero::ShiftItem& i : v.items) {
                if (i.is_trip && !seguono) usa(via.corse, i.trip.trip.code, "la corsa", "dal " + nome_turno(s, v));
                else if (!i.is_trip && i.activity.calendar) usa(via.calendari, i.activity.calendar->code, "il calendario", "da un'attivita' del " + nome_turno(s, v));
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

const LineDeviation* deviazione_numero(const LineTrip& t, int n) {
    const auto it = std::find_if(t.deviations.begin(), t.deviations.end(), [&](const LineDeviation& d) { return d.number == n; });
    return it == t.deviations.end() ? nullptr : &*it;
}

// --- Il comando -----------------------------------------------------------------------------------------------------------------------------------

std::vector<Code> codici_separati(const std::string& t, const std::string& parametro = "--linee", const char* esempio = "LN-000001;LN-000002") {
    std::vector<Code> v;
    for (const std::string& c : kzero::righe::dividi(t, ';')) {
        if (c.empty()) continue;
        if (!kzero::righe::codice_ok(c)) throw ErroreKZero(Errore::ValoreScrittoMale, parametro + " e' un elenco di codici separati da \";\" (es. \"" + esempio + "\").");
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
    const auto dai = [&](kzero::LineTripBody& x, const std::string& coda) {
        if (!x.trip.empty()) return;
        x.trip = libero("C-" + coda);
        x.calendar = libero("CAL-" + coda);
    };
    for (LineTrip& t : r.trips) {
        for (LineTripVersion& v : t.versions) dai(v, t.code + (v.number > 1 ? "-V" + std::to_string(v.number) : std::string()));
        for (LineDeviation& d : t.deviations) dai(d, t.code + "-D" + std::to_string(d.number));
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

// Due deviazioni che prendono lo stesso giorno (D4): una data aggiunta non e' mai ambigua, e la corsa non gira mai due volte.
[[noreturn]] void due_nello_stesso_giorno(const LineDeviation& a, const LineDeviation& b, Day g) {
    std::string m = "il " + data(g) + " lo prenderebbero due deviazioni della stessa corsa: " + nome_deviazione(a) + " e " + nome_deviazione(b);
    if (a.days.has_value() != b.days.has_value()) {
        const LineDeviation& tutta = a.days ? b : a;
        const LineDeviation& alcuni = a.days ? a : b;
        m += ". Per un cambio di alcuni giorni (" + giorni_testo(*alcuni.days) + ") durante uno di tutti i giorni: scrivere i giorni anche nella deviazione " +
             std::to_string(tutta.number) + " (gli altri: \"giorni: ...\"), e in quella di alcuni giorni tutte e due le modifiche";
    } else {
        m += ". Una deve finire prima che cominci l'altra (contano tutti i giorni del periodo, anche quelli in cui la corsa non gira), oppure avere giorni diversi";
    }
    non_ammessa(m);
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

// I giorni in cui la corsa farebbe quella deviazione, senza guardare le interruzioni (le date aggiunte contano: quei giorni gira davvero, S6).
int giorni_della_deviazione(const LineTrip& t, const LineTripVersion& v, const LineDeviation& d, const kzero::Index& idx) {
    const kzero::LineDays giorni(t, idx);
    const DateRange r = kzero::line_deviation_range(v, d);
    int n = 0;
    for (Day g = r.from; g <= r.to; ++g)
        if (const kzero::LineDay x = giorni.on(g); x.deviation && x.deviation->number == d.number && x.would_run()) ++n;
    return n;
}

// Le deviazioni delle versioni toccate: nel periodo della versione, con dei giorni che la versione ha, mai due lo stesso giorno, almeno un giorno in
// cui la corsa girerebbe. taglio: la fine di una linea accorcia da sola anche la deviazione, e non si rifiuta: se resta senza giorni si dice (S3).
void verifica_deviazioni(const LineRegister& r, const kzero::Index& idx, const std::set<std::pair<Code, int>>& toccate, bool taglio, Uscita& u) {
    for (const LineTrip& t : r.trips)
        for (const LineTripVersion& v : t.versions) {
            if (!toccate.count({t.code, v.number})) continue;
            const Day fine = kzero::line_version_full_end(r, v);
            const std::vector<const LineDeviation*> sue = kzero::line_deviations_of(t, v.number);
            for (const LineDeviation* d : sue) {
                const std::string chi = nome_deviazione(*d) + " della corsa " + t.code;
                if (d->to && *d->to < d->from) non_ammessa(chi + " finirebbe prima di cominciare");
                if (d->from < v.valid.from || d->from > v.valid.to || (d->to && *d->to > fine))
                    non_ammessa(chi + " resterebbe fuori dal periodo della versione " + std::to_string(v.number) + " (" + periodo({v.valid.from, fine}) +
                                "): una deviazione sta tutta dentro la sua versione. Prima correggere o togliere la deviazione (kzero correggi-deviazione, "
                                "kzero togli-deviazione); una che passa da una versione all'altra si scrive in due");
                if (d->days)
                    for (int i = 0; i < 7; ++i)
                        if (const auto g = static_cast<kzero::Weekday>(i); d->days->has(g) && !v.days.has(g))
                            non_ammessa(chi + " ha scritto il giorno " + kGiorni[i] + ", che la versione " + std::to_string(v.number) + " non ha (" + giorni_testo(v.days) +
                                        "): prima correggere i giorni della deviazione (kzero correggi-deviazione)");
                const LineTripVersion x = kzero::line_deviation_as_version(v, *d);
                if (const kzero::LineContent c = kzero::line_content_fault(x, r, idx); c.fault != kzero::LineContentFault::None)
                    non_ammessa(chi + " non torna: " + contenuto_testo(c, d->stops));
                for (const LineDeviation* e : sue) {
                    if (e == d) break;
                    if (const std::optional<Day> g = kzero::line_deviations_meet(*e, *d, fine)) due_nello_stesso_giorno(*e, *d, *g);
                }
                if (giorni_della_deviazione(t, v, *d, idx) > 0) continue;
                const std::string niente = " non avrebbe nessun giorno in cui la corsa gira (" + giorni_testo(x.days) + ", calendario di base " + v.base + ")";
                if (!taglio) non_ammessa(chi + niente + ": controllare i giorni e le date; una deviazione che non serve piu' si toglie (kzero togli-deviazione)");
                u.informazioni.push_back("Con questa fine " + chi + niente + ": resta scritta, e torna da sola se la fine si annulla.");
            }
        }
}

// Le deviazioni che questo comando non scrive ma che adesso valgono fino a un altro giorno, perche' la loro versione finisce prima o dopo: i giorni veri
// (line_deviation_range) prima e dopo, per tutti i comandi. Il primo giorno non si sposta mai: una deviazione comincia sempre dentro la sua versione.
void fine_spostata(const LineRegister& prima, const LineRegister& dopo, Uscita& u) {
    for (const LineTrip& t : dopo.trips) {
        const LineTrip* era = prima.trip(t.code);
        for (const LineTripVersion* v : kzero::line_versions_by_date(t))
            for (const LineDeviation* d : kzero::line_deviations_of(t, v->number)) {
                const LineDeviation* d_era = era ? deviazione_numero(*era, d->number) : nullptr;
                const LineTripVersion* v_era = d_era ? kzero::line_version(*era, d_era->version) : nullptr;
                if (!v_era || std::any_of(u.deviazioni.begin(), u.deviazioni.end(), [&](const DeviazioneToccata& x) { return x.corsa == t.code && x.numero == d->number; })) continue;
                const Day valeva = kzero::line_deviation_range(*v_era, *d_era).to, vale = kzero::line_deviation_range(*v, *d).to;
                if (valeva == vale) continue;
                u.informazioni.push_back("Corsa " + t.code + ": " + nome_deviazione(*d) + " adesso vale fino al " + data(vale) + (vale == v->valid.to ? ", l'ultimo giorno della versione" : "") +
                                         "; prima valeva fino al " + data(valeva) + "." +
                                         (u.azione == Azione::Fine ? " Nel registro resta com'era: annullata la fine, torna da sola." : ""));
            }
    }
}

// Le date aggiunte e le interruzioni di giorni in cui adesso la corsa non ha nessuna versione (o che la riprendono): non si cancellano, non danno elementi
// quei giorni e tornano da sole. Si dice solo quello che cambia con questo comando.
void senza_versione(const LineRegister& prima, const LineRegister& dopo, Uscita& u) {
    for (const LineTrip& t : dopo.trips) {
        const LineTrip* era = prima.trip(t.code);
        if (!era) continue;
        std::vector<std::string> perse, tornate;
        for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t)) {
            const bool a = kzero::line_version_on(*era, e->date), b = kzero::line_version_on(t, e->date);
            if (a && !b) perse.push_back("la data aggiunta del " + data(e->date));
            if (!a && b) tornate.push_back("la data aggiunta del " + data(e->date));
        }
        const auto con_versione = [](const LineTrip& c, const kzero::LineInterruption& i) {
            return std::any_of(c.versions.begin(), c.versions.end(), [&](const LineTripVersion& v) { return v.valid.to >= i.from && (!i.to || v.valid.from <= *i.to); });
        };
        for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(t)) {
            const bool a = con_versione(*era, *i), b = con_versione(t, *i);
            if (a && !b) perse.push_back("l'interruzione " + periodo_aperto(i->from, i->to));
            if (!a && b) tornate.push_back("l'interruzione " + periodo_aperto(i->from, i->to));
        }
        if (!perse.empty())
            u.informazioni.push_back("Corsa " + t.code + ": in quei giorni adesso non c'e' nessuna versione, quindi la corsa non gira; restano scritte nel registro, e valgono di "
                                     "nuovo da sole se la versione torna: " + elenco_di(perse) + ".");
        if (!tornate.empty()) u.informazioni.push_back("Corsa " + t.code + ": con la versione tornano a valere " + elenco_di(tornate) + ".");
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
    const std::vector<int>& numeri;   // dove stavano nell'ingresso: le righe dei turni sono a parte (K-049)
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
    };
    std::vector<Seguito> seguiti;
    struct Deviata {             // una deviazione scritta o cambiata: per dire chi ha la corsa della sua versione
        Code corsa;
        int numero = 0;
    };
    std::vector<Deviata> deviate;
    std::vector<Code> fermate;   // le corse di linea con un'interruzione scritta, cambiata o tolta
    std::vector<std::pair<Code, kzero::LineInterruption>> tolte;   // togli-interruzione: com'erano

    Comando(const Lettura& v, const Parametri& q, const std::vector<std::string>& rr, const std::vector<int>& nn) : vecchia(v), par(q), righe(rr), numeri(nn), p(v.pacchetto), idx(v.pacchetto), r(v.pacchetto.line_register) {
        r.present = true;
        segno = {{par.riferimento, par.data_sblocco ? *par.data_sblocco : 0}, par.utente};
    }

    int riga_vera(int k) const { return k > 0 && static_cast<std::size_t>(k) <= numeri.size() ? numeri[static_cast<std::size_t>(k) - 1] : k; }
    kzero::LineInput leggi(kzero::LineInputMode m) const {
        kzero::LineInput in = kzero::parse_line_input(righe, m);
        in.line = riga_vera(in.line);
        if (in.fault != kzero::LineInputFault::None) errore_righe(in);
        return in;
    }
    void applica(LineTripVersion& v, const kzero::LineInput& in, bool da_zero, std::vector<std::string>* cosa = nullptr) {
        kzero::LineApply a = kzero::apply_line_input(v, in, da_zero, r, idx);
        a.line = riga_vera(a.line);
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
        // Una deviazione e' di una versione sola: se vale ancora da quel giorno, prima la sistema una persona (non si sposta da sola sulla versione nuova).
        if (!buco) {
            std::vector<std::string> ancora;
            for (const LineDeviation* d : kzero::line_deviations_of(t, quella->number)) {
                if (d->to && *d->to < x) continue;
                const std::string n = std::to_string(d->number);
                ancora.push_back(nome_deviazione(*d) + ": " +
                                 (d->from >= x ? "comincia da quel giorno in poi, prima toglierla (kzero togli-deviazione --corsa " + t.code + " --deviazione " + n + ")"
                                  : d->to      ? "prima farla finire il " + data(x - 1) + " (kzero correggi-deviazione --corsa " + t.code + " --deviazione " + n + ", \"al: " +
                                                data(x - 1) + "\")"
                                               : "prima chiuderla il " + data(x - 1) + " (kzero chiudi-deviazione --corsa " + t.code + " --deviazione " + n + " --al " +
                                                data(x - 1) + ")"));
            }
            if (!ancora.empty())
                non_ammessa("la versione " + std::to_string(quella->number) + " della corsa " + t.code + " ha " + (ancora.size() == 1 ? "una deviazione che vale" : "delle deviazioni che valgono") +
                            " ancora dal " + data(x) + " in poi: " + elenco_di(ancora, "; ") + "; poi cambiare la corsa e, se serve ancora, riscriverla sulla versione nuova (kzero "
                            "nuova-deviazione --corsa " + t.code + " --dal " + data(x) + ")");
        }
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
        seguiti.push_back({base.trip, t.code, v.number, {x, buco ? v.valid.to : base.valid.to}});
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
        if (const std::vector<const LineDeviation*> sue = kzero::line_deviations_of(t, v->number); !sue.empty()) {
            std::vector<std::string> nomi;
            for (const LineDeviation* d : sue) nomi.push_back(nome_deviazione(*d));
            // D6: i pezzi nuovi delle deviazioni li scrive una persona. Se cambiano solo i confini si puo', e si dice.
            std::set<Code> linee_prima, linee_dopo;
            for (const kzero::LinePart& y : com_era.lines) linee_prima.insert(y.line.code);
            for (const kzero::LinePart& y : v->lines) linee_dopo.insert(y.line.code);
            if (linee_prima != linee_dopo)
                non_ammessa("le linee della versione " + std::to_string(v->number) + " cambiano, e una deviazione fa sempre le linee della sua versione: " + elenco_di(nomi) +
                            ". Prima togliere le deviazioni (kzero togli-deviazione --corsa " + t.code + " --deviazione N), poi correggere le linee, poi riscriverle (kzero "
                            "nuova-deviazione --corsa " + t.code + " --dal ...)");
            const bool cambia_cosa_fa = std::any_of(cosa.begin(), cosa.end(), [](const std::string& c) { return c != "giorni" && c != "calendario"; });
            if (cambia_cosa_fa)
                u.informazioni.push_back(std::string(nomi.size() == 1 ? "Attenzione: ha un contenuto suo, che non cambia, " : "Attenzione: hanno un contenuto loro, che non cambia, ") +
                                         elenco_di(nomi) + ". Se la correzione vale anche li', scriverla anche li' (kzero correggi-deviazione).");
        }
        if (v->valid.to != com_era.valid.to) cosa.insert(cosa.begin(), "al");
        if (v->valid.from != com_era.valid.from) cosa.insert(cosa.begin(), "dal");
        if (cosa.empty()) non_ammessa("nessun valore cambia");
        LineEdit scritta{segno, cosa};   // la correzione resta scritta; il codice della corsa e' lo stesso
        // K-049: le fermate che faceva l'ultimo giorno in cui ha girato, per dire "prima" sul turno. Solo se per chi guida cambia qualcosa.
        if (const auto prima = kzero::stops_before(t, com_era, segno.mark.date, idx); prima && !kzero::same_stops(*prima, v->stops)) scritta.previous_stops = *prima;
        v->edits.push_back(std::move(scritta));
        u.cosa = cosa;
        u.corsa = t.code;
        u.versione = v->number;
        for (const kzero::LinePart& y : v->lines) u.linee.push_back(y.line.code);
        toccate.insert({t.code, v->number});
        u.versioni.push_back({t.code, v->number, "corretta", com_era.valid, v->valid, v->trip});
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
                if (v.valid.from >= x) dopo.push_back(nome_versione(t.code, v) + ": comincia dal " + data(x) + " in poi. Prima toglierla (kzero togli-corsa-linea)");
                else if (!altre.empty()) insieme.push_back(nome_versione(t.code, v) + " fa anche " + elenco_di(altre));
                else
                    for (const LineDeviation* d : kzero::line_deviations_of(t, v.number))
                        if (d->from >= x)
                            dopo.push_back(nome_deviazione(*d) + " della corsa " + t.code + ": comincia dal " + data(x) + " in poi. Prima toglierla (kzero togli-deviazione --corsa " +
                                           t.code + " --deviazione " + std::to_string(d->number) + ")");
            }
        if (!insieme.empty())
            non_ammessa("dal " + data(x) + " " + elenco_di(insieme, "; ") + ", che non e' tra le linee che finiscono. Prima cambiare la corsa da quel giorno senza la linea che finisce (kzero "
                        "cambia-corsa-linea --dal " + data(x) + ")");
        if (!dopo.empty()) non_ammessa(elenco_di(dopo, "; "));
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
                seguiti.push_back({v.trip, t.code, 0, {x, prima.to}});
                // Le deviazioni che valevano ancora: i loro giorni si ricavano dal periodo della versione, non si riscrivono.
                for (const LineDeviation* d : kzero::line_deviations_of(t, v.number)) {
                    if (d->to && *d->to < x) continue;
                    seguiti.push_back({d->trip, t.code, 0, {x, d->to ? std::min(*d->to, prima.to) : prima.to}});
                }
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

    // --- Le deviazioni (K-046) ---

    LineDeviation& deviazione_di(LineTrip& t) {
        for (LineDeviation& d : t.deviations)
            if (d.number == par.deviazione) return d;
        non_trovata("La corsa di linea " + t.code + " non ha la deviazione " + std::to_string(par.deviazione));
    }
    // Una fine scritta adesso dopo la fine della versione: una deviazione che passa da una versione all'altra si scrive in due.
    void fine_dentro(const LineTrip& t, const LineTripVersion& v, const LineDeviation& d) const {
        if (d.to && *d.to < d.from) non_ammessa("la deviazione finirebbe (" + data(*d.to) + ") prima di cominciare (" + data(d.from) + ")");
        if (d.to && *d.to > v.valid.to)
            non_ammessa("la deviazione finirebbe il " + data(*d.to) + ", dopo la fine della versione " + std::to_string(v.number) + " della corsa " + t.code + " (" + periodo(v.valid) +
                        "): una deviazione sta tutta dentro la sua versione. Farla finire entro il " + data(v.valid.to) + " e, se continua, scriverne un'altra sulla versione dopo; "
                        "oppure lasciarla aperta");
    }
    // Mette le righe nella deviazione. Le linee e il calendario di base sono quelli della versione, sempre: si cambiano solo i pezzi.
    void applica_deviazione(const LineTripVersion& v, LineDeviation& d, const kzero::LineInput& in, std::vector<std::string>& cosa) {
        if (in.lines) {
            std::multiset<Code> sue, scritte;
            for (const kzero::LinePart& y : v.lines) sue.insert(y.line.code);
            for (const kzero::LinePart& y : *in.lines) scritte.insert(y.line.code);
            if (sue != scritte)
                non_ammessa("una deviazione fa sempre le linee della sua versione (" + elenco_di(std::vector<std::string>(sue.begin(), sue.end())) +
                            "): con \"linea: ...\" si cambiano solo i pezzi. Per cambiare le linee c'e' kzero cambia-corsa-linea");
        }
        const std::optional<kzero::Weekdays> giorni_prima = d.days;
        LineTripVersion x = kzero::line_deviation_as_version(v, d);
        applica(x, in, false, &cosa);
        static_cast<kzero::LineTripBody&>(d) = x;
        if (in.days) d.days = *in.days;
        if (in.days_of_version) d.days.reset();
        cosa.erase(std::remove(cosa.begin(), cosa.end(), "giorni"), cosa.end());
        const bool stessi = giorni_prima.has_value() == d.days.has_value() && (!d.days || giorni_testo(*giorni_prima) == giorni_testo(*d.days));
        if (!stessi) cosa.insert(cosa.begin(), "giorni");
    }
    void diversa_dalla_versione(const LineTripVersion& v, const LineDeviation& d) const {
        if (linee::contenuto(v) == linee::contenuto(d))
            non_ammessa("la deviazione farebbe esattamente quello che fa la versione " + std::to_string(v.number) + ": serve almeno un valore diverso (fermate, orari, km, coincidenze, "
                        "pezzi, testo esposto o nota). Per far girare la corsa in un giorno in piu' c'e' kzero aggiungi-date-corsa, per fermarla kzero interrompi-corse");
    }
    void tocca(const LineTrip& t, const LineTripVersion& v, const LineDeviation& d, const char* stato, const std::optional<Aperto>& prima) {
        u.corsa = t.code;
        u.versione = v.number;
        u.deviazione = d.number;
        for (const kzero::LinePart& y : v.lines) u.linee.push_back(y.line.code);
        toccate.insert({t.code, v.number});
        u.deviazioni.push_back({t.code, d.number, v.number, stato, prima, Aperto{d.from, d.to}, d.trip});
        deviate.push_back({t.code, d.number});
        if (!d.to)
            u.informazioni.push_back("La deviazione e' APERTA: adesso vale fino al " + data(v.valid.to) + ", la fine della sua versione. Quando finisce, chiuderla (kzero chiudi-deviazione "
                                     "--corsa " + t.code + " --deviazione " + std::to_string(d.number) + " --al ...).");
    }
    std::string della_corsa(const LineTrip& t, const LineDeviation& d) const { return "Deviazione " + std::to_string(d.number) + " della corsa " + t.code + " (" + t.name + ")"; }

    void nuova_deviazione() {
        LineTrip& t = corsa_di(r, par.corsa);
        const Day x = *par.dal;
        const kzero::LineInput in = leggi(kzero::LineInputMode::NewDeviation);
        if (!in.reason) non_ammessa("serve anche \"motivo: ...\" (perche' la corsa cambia per un po'; senza nomi di persone)");
        const LineTripVersion* v = kzero::line_version_on(t, x);
        if (!v) non_ammessa("il " + data(x) + " la corsa " + t.code + " non ha nessuna versione: una deviazione e' un cambio temporaneo di una versione");
        LineDeviation d;
        static_cast<kzero::LineTripBody&>(d) = *v;
        d.trip.clear();
        d.calendar.clear();
        d.number = numero_deviazione(r, t);
        d.version = v->number;
        d.from = x;
        d.to = par.al;
        d.reason = *in.reason;
        d.mark = segno;
        fine_dentro(t, *v, d);
        applica_deviazione(*v, d, in, u.cosa);
        diversa_dalla_versione(*v, d);
        t.deviations.push_back(d);
        tocca(t, *v, d, "nuova", std::nullopt);
        u.titolo = della_corsa(t, d) + ", nuova: " + periodo_aperto(d.from, d.to) + (d.days ? ", solo " + giorni_testo(*d.days) : std::string()) + ", dal contenuto della versione " +
                   std::to_string(v->number) + ". Motivo: " + d.reason + ". La versione non cambia: finita la deviazione, la corsa torna da sola al suo percorso.";
        nota = "deviazione nuova: " + t.code + ", deviazione " + std::to_string(d.number);
    }
    void correggi_deviazione() {
        LineTrip& t = corsa_di(r, par.corsa);
        LineDeviation& d = deviazione_di(t);
        const LineTripVersion& v = *versione_di(t, d.version);
        const LineDeviation era = d;
        const kzero::LineInput in = leggi(kzero::LineInputMode::CorrectDeviation);
        if (in.from) d.from = *in.from;
        if (in.to) d.to = *in.to;
        if (in.to_open) d.to.reset();
        if (in.reason) d.reason = *in.reason;
        if (d.from < v.valid.from || d.from > v.valid.to)
            non_ammessa("la deviazione comincerebbe il " + data(d.from) + ", fuori dal periodo della versione " + std::to_string(v.number) + " (" + periodo(v.valid) +
                        "): e' di quella versione. Per un'altra, toglierla e riscriverla");
        if (d.to != era.to || d.from != era.from) fine_dentro(t, v, d);
        std::vector<std::string> cosa;
        applica_deviazione(v, d, in, cosa);
        if (std::any_of(cosa.begin(), cosa.end(), [](const std::string& c) { return c != "giorni"; })) diversa_dalla_versione(v, d);
        if (d.reason != era.reason) cosa.insert(cosa.begin(), "motivo");
        if (d.to != era.to) cosa.insert(cosa.begin(), "al");
        if (d.from != era.from) cosa.insert(cosa.begin(), "dal");
        if (cosa.empty()) non_ammessa("nessun valore cambia");
        d.edits.push_back({segno, cosa});
        u.cosa = cosa;
        tocca(t, v, d, "corretta", Aperto{era.from, era.to});
        u.titolo = della_corsa(t, d) + ": corretta, con lo stesso codice della corsa (" + d.trip + ").";
        nota = "deviazione corretta: " + t.code + ", deviazione " + std::to_string(d.number);
    }
    void al_o_riapri() const {
        if (par.al.has_value() == par.riapri) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --al (l'ultimo giorno) oppure --riapri.");
    }
    void chiudi_deviazione() {
        al_o_riapri();
        LineTrip& t = corsa_di(r, par.corsa);
        LineDeviation& d = deviazione_di(t);
        const LineTripVersion& v = *versione_di(t, d.version);
        const Aperto era{d.from, d.to};
        if (!par.riapri && d.to)
            non_ammessa("la deviazione " + std::to_string(d.number) + " della corsa " + t.code + " ha gia' la fine (" + data(*d.to) + "): per cambiarla kzero correggi-deviazione (\"al: ...\")");
        if (par.riapri && !d.to) non_ammessa("la deviazione " + std::to_string(d.number) + " della corsa " + t.code + " e' gia' aperta");
        d.to = par.al;
        fine_dentro(t, v, d);
        d.edits.push_back({segno, {"al"}});
        u.cosa = {"al"};
        tocca(t, v, d, par.riapri ? "riaperta" : "chiusa", era);
        u.titolo = della_corsa(t, d) + (par.riapri ? ": riaperta (finiva il " + data(*era.al) + ")." : ": chiusa, l'ultimo giorno e' il " + data(*d.to) + ". Dal giorno dopo la corsa torna al percorso "
                                                                                                    "della versione " + std::to_string(v.number) + ".");
        nota = std::string("deviazione ") + (par.riapri ? "riaperta" : "chiusa") + ": " + t.code + ", deviazione " + std::to_string(d.number);
    }
    void togli_deviazione() {
        LineTrip& t = corsa_di(r, par.corsa);
        const LineDeviation via = deviazione_di(t);
        const LineTripVersion& v = *versione_di(t, via.version);
        t.deviations.erase(std::find_if(t.deviations.begin(), t.deviations.end(), [&](const LineDeviation& d) { return d.number == via.number; }));
        segna_tolta(t.code, {});
        r.removed.back().deviations = {via.number};
        u.corsa = t.code;
        u.versione = v.number;
        u.deviazione = via.number;
        for (const kzero::LinePart& y : v.lines) u.linee.push_back(y.line.code);
        toccate.insert({t.code, v.number});
        u.deviazioni.push_back({t.code, via.number, v.number, "tolta", Aperto{via.from, via.to}, std::nullopt, via.trip});
        u.titolo = della_corsa(t, via) + ": tolta (" + periodo_aperto(via.from, via.to) + "). Quei giorni la corsa fa il percorso della versione " + std::to_string(v.number) +
                   "; il numero " + std::to_string(via.number) + " non si da' piu'.";
        nota = "deviazione tolta: " + t.code + ", deviazione " + std::to_string(via.number);
    }

    // --- Le interruzioni (K-046) ---

    // Le corse di un'interruzione: scritte una per una (linee vuoto), o tutte quelle di una o piu' linee, o di un lotto.
    struct Gruppo {
        std::vector<Code> corse, linee;
        bool ha(const Code& l) const { return linee.empty() || std::find(linee.begin(), linee.end(), l) != linee.end(); }
        std::string parametri(const Parametri& p) const {
            return !p.corse.empty() ? "--corse \"" + p.corse + "\"" : !p.linee.empty() ? "--linee \"" + p.linee + "\"" : "--lotto " + p.lotto;
        }
    };
    Gruppo gruppo() {
        if ((par.corse.empty() ? 0 : 1) + (par.linee.empty() ? 0 : 1) + (par.lotto.empty() ? 0 : 1) != 1)
            throw ErroreKZero(Errore::ParametroObbligatorio, "Serve uno solo tra --corse (una o piu', separate da \";\"), --linee e --lotto.");
        Gruppo g;
        if (!par.corse.empty()) {
            g.corse = codici_separati(par.corse, "--corse", "CL-000001;CL-000002");
            if (g.corse.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve almeno una corsa in --corse.");
            for (const Code& c : g.corse) corsa_di(r, c);
            return g;
        }
        g.linee = quali_linee();
        u.linee = g.linee;
        for (const LineTrip& t : r.trips)
            if (std::any_of(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& v) {
                    return std::any_of(v.lines.begin(), v.lines.end(), [&](const kzero::LinePart& y) { return g.ha(y.line.code); });
                }))
                g.corse.push_back(t.code);
        if (g.corse.empty()) non_ammessa("nessuna corsa fa le linee indicate");
        return g;
    }
    // K-048. Per annullare serve la conferma scritta, e una nuova per ogni giorno annullato in piu' (si guarda il periodo scritto). Ridare giorni alla corsa non la chiede mai.
    kzero::LineConfirmation conferma(const kzero::LineInput& in, const Gruppo& g, const std::string& per_che_cosa, Day dal, const std::optional<Day>& al) const {
        if (!in.confirmed_from || !in.confirmed_when)
            non_ammessa(per_che_cosa + " serve la conferma scritta, con le due righe \"confermata da: ...\" (es. mail del committente, senza nomi di persone) e \"confermata il: AAAA-MM-GG HH:MM\". Senza "
                        "conferma la corsa si fa. Se potrebbe non farsi: kzero nuovo-preavviso " + g.parametri(par) + " --dal " + data(dal) + " --al " + (al ? data(*al) : std::string("AAAA-MM-GG")) +
                        ", con \"motivo: ...\"");
        if (in.confirmed_when->first > segno_data(par))
            non_ammessa("la conferma e' del " + data(in.confirmed_when->first) + ", dopo la data del comando (" + data(segno_data(par)) + ")");
        return {*in.confirmed_from, in.confirmed_when->first, in.confirmed_when->second};
    }
    static std::string annullarla_di_nuovo(const Code& c, const kzero::LineInterruption& i) {
        return "e' da riorganizzare: si deve fare, e nessuno la fa. Per annullarla di nuovo: kzero correggi-interruzione --corse " + c + " --dal " + data(i.from) + ", con una conferma nuova (\"confermata da: "
               "...\", \"confermata il: ...\")";
    }
    // I giorni del periodo in cui la corsa girerebbe (le date aggiunte contano, S6): tutti, e quelli in cui fa una linea del gruppo; e le altre linee fatte.
    struct Giri {
        std::set<Day> tutti, del_gruppo;
        std::set<Code> altre;
    };
    Giri giri(const LineTrip& t, const Gruppo& g, const Aperto& quando) const {
        Giri x;
        const std::optional<DateRange> tutto = kzero::line_trip_range(t);
        if (!tutto) return x;
        const kzero::LineDays giorni(t, idx);
        for (Day d = std::max(quando.dal, tutto->from); d <= (quando.al ? std::min(*quando.al, tutto->to) : tutto->to); ++d) {
            const kzero::LineDay y = giorni.on(d);
            if (!y.would_run()) continue;
            x.tutti.insert(d);
            for (const kzero::LinePart& q : y.version->lines) {
                if (g.ha(q.line.code)) x.del_gruppo.insert(d);
                else x.altre.insert(q.line.code);
            }
        }
        return x;
    }
    [[noreturn]] void anche_altre_linee(const std::vector<std::string>& insieme) const {
        non_ammessa("in quei giorni " + elenco_di(insieme, "; ") + ": fermando la corsa si fermerebbe anche quello che non e' indicato. Indicare le corse da fermare, una per una (--corse "
                    "\"CL-...;CL-...\")");
    }
    static bool insieme(const Aperto& a, const Aperto& b) { return (!a.al || b.dal <= *a.al) && (!b.al || a.dal <= *b.al); }
    // Niente sopra un'altra interruzione, niente sopra una data aggiunta (prima si toglie una delle due). quale: quella che si sta scrivendo (posizione).
    void posto_libero(const LineTrip& t, const Aperto& quando, std::optional<Day> quale, std::vector<std::string>& contro) const {
        for (const kzero::LineInterruption& i : t.interruptions)
            if ((!quale || i.from != *quale) && insieme(quando, {i.from, i.to})) contro.push_back("la corsa " + t.code + " ha gia' " + nome_interruzione(i) + ", che si sovrappone" + (i.to_reorganize ? ". In quei giorni " + annullarla_di_nuovo(t.code, i) : std::string()));
        std::vector<std::string> date;
        for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t))
            if (insieme(quando, {e->date, e->date})) date.push_back(data(e->date));
        if (!date.empty())
            contro.push_back("la corsa " + t.code + " ha in quei giorni " + (date.size() == 1 ? "una data aggiunta (" : "delle date aggiunte (") + elenco_di(date) +
                             "): prima si toglie una delle due (kzero togli-date-corsa --corsa " + t.code + " --date \"" + elenco_di(date, ";") + "\")");
    }
    std::string quante_corse(std::size_t n) const { return n == 1 ? "1 corsa" : std::to_string(n) + " corse"; }

    // O tutte o nessuna: prima si guarda tutto il gruppo, poi si scrive.
    void interrompi() {
        const Gruppo g = gruppo();
        const Aperto quando{*par.dal, par.al};
        if (quando.al && *quando.al < quando.dal) non_ammessa("l'interruzione finirebbe (" + data(*quando.al) + ") prima di cominciare (" + data(quando.dal) + ")");
        const std::optional<kzero::LineStopBy> chi = par.decisa_da == "causa esterna" ? std::nullopt : kzero::line_stop_by(par.decisa_da);
        if (!chi) throw ErroreKZero(Errore::ValoreNonAmmesso, "--decisa-da e' uno di questi: azienda, causa_esterna, committente.");
        const kzero::LineInput in = leggi(kzero::LineInputMode::NewInterruption);
        if (!in.reason) non_ammessa("serve anche \"motivo: ...\" (perche' la corsa non si fa; senza nomi di persone)");
        const kzero::LineConfirmation confermata = conferma(in, g, "per annullare una corsa", quando.dal, quando.al);
        std::vector<Code> da_fermare, non_girano;
        std::vector<std::string> insieme_a, contro;
        for (const Code& c : g.corse) {
            const LineTrip& t = corsa_di(r, c);
            const Giri x = giri(t, g, quando);
            if (x.del_gruppo.empty()) {
                u.saltate.push_back({c, "non_gira", std::nullopt});
                non_girano.push_back(c);
                continue;
            }
            if (!x.altre.empty()) {
                insieme_a.push_back("la corsa " + c + " fa anche " + elenco_di(std::vector<std::string>(x.altre.begin(), x.altre.end())));
                continue;
            }
            // Gia' ferma in tutti quei giorni (S5): si salta, e si dice cosa fare se quell'interruzione cambia.
            const kzero::LineInterruption* gia = nullptr;
            const bool tutti = std::all_of(x.tutti.begin(), x.tutti.end(), [&](Day d) {
                for (const kzero::LineInterruption& i : t.interruptions)
                    if (i.covers(d)) {
                        gia = &i;
                        return true;
                    }
                return false;
            });
            if (tutti) {
                u.saltate.push_back({c, "gia_ferma", Aperto{gia->from, gia->to}});
                if (const auto r = std::find_if(t.interruptions.begin(), t.interruptions.end(), [&](const kzero::LineInterruption& i) { return i.to_reorganize && insieme(quando, {i.from, i.to}); });
                    r != t.interruptions.end()) {
                    u.informazioni.push_back("La corsa " + c + " in quei giorni " + annullarla_di_nuovo(c, *r) + ".");
                    continue;
                }
                u.informazioni.push_back("La corsa " + c + " in quei giorni e' gia' ferma per " + nome_interruzione(*gia) + ": non ne ha un'altra. Se quella finisce prima o si toglie, questa va scritta "
                                         "anche per lei (kzero interrompi-corse --corse " + c + ").");
                continue;
            }
            posto_libero(t, quando, std::nullopt, contro);
            da_fermare.push_back(c);
        }
        if (!insieme_a.empty()) anche_altre_linee(insieme_a);
        if (!contro.empty()) non_ammessa(elenco_di(contro, "; "));
        if (da_fermare.empty())
            non_ammessa(non_girano.size() == g.corse.size() ? "in quei giorni (" + periodo_aperto(quando) + ") " + (g.corse.size() == 1 ? "la corsa " + g.corse.front() + " non gira mai" : "nessuna delle corse gira")
                                                            : "in quei giorni (" + periodo_aperto(quando) + ") non c'e' niente da fermare: le corse non girano o sono gia' ferme (" +
                                                                  elenco_di(u.informazioni, " ") + ")");
        if (!non_girano.empty()) u.informazioni.push_back("In quei giorni non girano, quindi non cambiano: " + elenco_di(non_girano) + ".");
        for (const Code& c : da_fermare) {
            kzero::LineInterruption i;
            i.from = quando.dal;
            i.to = quando.al;
            i.by = *chi;
            i.reason = *in.reason;
            i.mark = segno;
            i.confirmation = confermata;
            i.choices = in.choices;
            corsa_di(r, c).interruptions.push_back(i);
            u.interruzioni.push_back({c, "nuova", std::nullopt, quando, *chi, i.reason});
            fermate.push_back(c);
        }
        if (da_fermare.size() == 1) u.corsa = da_fermare.front();
        u.titolo = "Interruzione " + periodo_aperto(quando) + ", decisa " + chi_testo(*chi) + ": " + (da_fermare.size() == 1 ? "si ferma la corsa " : "si fermano " + quante_corse(da_fermare.size()) + ", ") +
                   elenco_di(da_fermare) + ". Motivo: " + *in.reason + ". Vale per tutte le versioni e le deviazioni, anche per quelle scritte dopo.";
        if (!quando.al) aperta(g);
        nota = "interruzione di corse di linea: " + elenco_di(da_fermare);
    }
    void aperta(const Gruppo& g) {
        u.informazioni.push_back("L'interruzione e' APERTA: resta finche' non la si chiude (kzero chiudi-interruzione " + g.parametri(par) + " --dal " + data(u.interruzioni.front().dopo->dal) +
                                 " --al ...).");
    }
    // Le interruzioni del gruppo che cominciano il giorno --dal. Se non sono tutte uguali si indicano le corse: il programma non sceglie (P5).
    // diverse: chi rida' soltanto dei giorni le accetta anche diverse, perche' non c'e' niente da scegliere (K-048).
    std::vector<std::pair<Code, kzero::LineInterruption*>> quelle_dal(const Gruppo& g, bool diverse = false) {
        const Day x = *par.dal;
        std::vector<std::pair<Code, kzero::LineInterruption*>> v;
        std::vector<Code> senza;
        for (const Code& c : g.corse) {
            kzero::LineInterruption* i = nullptr;
            for (kzero::LineInterruption& y : corsa_di(r, c).interruptions)
                if (y.from == x) i = &y;
            if (i) v.push_back({c, i});
            else senza.push_back(c);
        }
        if (v.empty()) non_trovata("Nessuna interruzione che comincia il " + data(x) + " per " + elenco_di(g.corse));
        if (!senza.empty() && g.linee.empty()) non_trovata("Nessuna interruzione che comincia il " + data(x) + " per " + elenco_di(senza));
        if (!senza.empty()) u.informazioni.push_back("Non hanno un'interruzione che comincia il " + data(x) + ", quindi non cambiano: " + elenco_di(senza) + ".");
        const kzero::LineInterruption& a = *v.front().second;
        if (!diverse && std::any_of(v.begin(), v.end(), [&](const auto& y) { return !uguali(a, *y.second); })) {
            std::vector<std::string> quali;
            for (const auto& [c, i] : v) quali.push_back(c + ", " + nome_interruzione(*i));
            non_ammessa("le interruzioni che cominciano il " + data(x) + " non sono tutte uguali: " + elenco_di(quali, "; ") + ". Indicare le corse, quelle uguali insieme (--corse)");
        }
        std::vector<std::string> altre;
        for (const auto& [c, i] : v)
            if (const Giri y = giri(corsa_di(r, c), g, {i->from, i->to}); !y.altre.empty())
                altre.push_back("la corsa " + c + " fa anche " + elenco_di(std::vector<std::string>(y.altre.begin(), y.altre.end())));
        if (!altre.empty()) anche_altre_linee(altre);
        return v;
    }
    // Il periodo nuovo di un'interruzione che c'e' gia': libero, e con almeno un giorno in cui la corsa girerebbe, per tutte le corse o per nessuna.
    void periodo_nuovo(const Gruppo& g, const std::vector<std::pair<Code, kzero::LineInterruption*>>& v, const Aperto& quando) {
        if (quando.al && *quando.al < quando.dal) non_ammessa("l'interruzione finirebbe (" + data(*quando.al) + ") prima di cominciare (" + data(quando.dal) + ")");
        std::vector<std::string> contro, altre;
        for (const auto& [c, i] : v) {
            const LineTrip& t = corsa_di(r, c);
            const Giri x = giri(t, g, quando);
            if (!x.altre.empty() && !x.del_gruppo.empty()) altre.push_back("la corsa " + c + " fa anche " + elenco_di(std::vector<std::string>(x.altre.begin(), x.altre.end())));
            posto_libero(t, quando, i->from, contro);
            if (x.tutti.empty()) contro.push_back("la corsa " + c + " in quei giorni (" + periodo_aperto(quando) + ") non gira mai");
        }
        if (!altre.empty()) anche_altre_linee(altre);
        if (!contro.empty()) non_ammessa(elenco_di(contro, "; "));
    }
    void scrivi_interruzioni(const std::vector<std::pair<Code, kzero::LineInterruption*>>& v, const kzero::LineInterruption& nuova, const std::vector<std::string>& cosa, const char* stato) {
        for (const auto& [c, i] : v) {
            const Aperto era{i->from, i->to};
            i->from = nuova.from;
            i->to = nuova.to;
            i->by = nuova.by;
            i->reason = nuova.reason;
            i->edits.push_back({segno, cosa, i->confirmation != nuova.confirmation ? i->confirmation : std::nullopt});
            i->confirmation = nuova.confirmation;
            i->choices = nuova.choices;
            i->to_reorganize = nuova.to_reorganize;
            u.interruzioni.push_back({c, stato, era, Aperto{i->from, i->to}, i->by, i->reason});
            fermate.push_back(c);
        }
        u.cosa = cosa;
        if (v.size() == 1) u.corsa = v.front().first;
    }
    // Due interruzioni che si possono correggere insieme (quelle_dal): il comando ne cambia una sola cosa, uguale per tutte.
    static bool uguali(const kzero::LineInterruption& a, const kzero::LineInterruption& b) {
        return b.to == a.to && b.by == a.by && b.reason == a.reason && b.confirmation == a.confirmation && b.choices == a.choices && b.to_reorganize.has_value() == a.to_reorganize.has_value();
    }
    // I giorni gia' passati che una interruzione tolta rida' alla corsa: tornano come se si fosse fatta. Come lasciarli annullati: si toglie solo da --data in poi; una che e' gia' finita non si
    // tocca (accorciarla no, allungarla chiede una conferma). Un comando per ogni insieme di interruzioni uguali: quelle diverse insieme si rifiutano.
    std::vector<std::string> lasciare_i_passati(const ritorni::Esito& e) const {
        const Day oggi = segno.mark.date;
        std::vector<std::pair<const kzero::LineInterruption*, std::vector<Code>>> insiemi;
        std::vector<Code> finite;
        for (const auto& [c, i] : tolte) {
            if (std::none_of(e.tornate.begin(), e.tornate.end(), [&, c_ = c](const ritorni::Giro& g) { return g.corsa == c_ && g.giorno < oggi; })) continue;
            if (i.to && *i.to < oggi) {
                finite.push_back(c);
                continue;
            }
            auto x = std::find_if(insiemi.begin(), insiemi.end(), [&, i_ = &i](const auto& y) { return uguali(*y.first, *i_); });
            if (x == insiemi.end()) x = insiemi.insert(insiemi.end(), {&i, {}});
            x->second.push_back(c);
        }
        std::vector<std::string> v;
        for (const auto& [i, corse] : insiemi) v.push_back("kzero correggi-interruzione --corse \"" + elenco_di(corse, ";") + "\" --dal " + data(i->from) + ", con \"al: " + data(oggi - 1) + "\"");
        if (!finite.empty()) v.push_back((finite.size() == 1 ? "l'interruzione della corsa " : "le interruzioni delle corse ") + elenco_di(finite) + (finite.size() == 1 ? " e' gia' finita" : " sono gia' finite") + ": basta non toglier" + (finite.size() == 1 ? "la" : "le"));
        return v;
    }
    static std::string codici_di(const std::vector<std::pair<Code, kzero::LineInterruption*>>& v) {
        std::vector<std::string> x;
        for (const auto& y : v) x.push_back(y.first);
        return elenco_di(x);
    }
    void correggi_interruzione() {
        const Gruppo g = gruppo();
        const auto v = quelle_dal(g);
        const kzero::LineInput in = leggi(kzero::LineInputMode::CorrectInterruption);
        const kzero::LineInterruption era = *v.front().second;
        kzero::LineInterruption i = era;
        if (in.from) i.from = *in.from;
        if (in.to) i.to = *in.to;
        if (in.to_open) i.to.reset();
        if (in.by) i.by = *in.by;
        if (in.reason) i.reason = *in.reason;
        if (in.view_set) i.choices.view = in.choices.view;
        if (in.hours_set) i.choices.hours = in.choices.hours;
        if (in.no_trips_set) i.choices.no_trips = in.choices.no_trips;
        const bool di_piu = i.from < era.from || (era.to && (!i.to || *i.to > *era.to));
        if (di_piu || in.confirmed_from || in.confirmed_when) {
            i.confirmation = conferma(in, g, di_piu ? "per annullare altri giorni" : "per scrivere la conferma", i.from, i.to);
            i.to_reorganize.reset();   // annullata di nuovo: non si deve piu' fare
        }
        std::vector<std::string> cosa;
        if (i.from != era.from) cosa.push_back("dal");
        if (i.to != era.to) cosa.push_back("al");
        if (i.by != era.by) cosa.push_back("decisa_da");
        if (i.reason != era.reason) cosa.push_back("motivo");
        if (i.confirmation != era.confirmation) cosa.push_back("conferma");
        if (i.choices.view != era.choices.view) cosa.push_back("come_si_vede");
        if (i.choices.hours != era.choices.hours) cosa.push_back("orario_autista");
        if (i.choices.no_trips != era.choices.no_trips) cosa.push_back("senza_corse");
        if (era.to_reorganize && !i.to_reorganize) cosa.push_back("da_riorganizzare");
        if (cosa.empty()) non_ammessa("nessun valore cambia");
        if (i.from != era.from || i.to != era.to) periodo_nuovo(g, v, {i.from, i.to});
        scrivi_interruzioni(v, i, cosa, "corretta");
        u.titolo = "Interruzione corretta per " + codici_di(v) + ": adesso " + periodo_aperto(i.from, i.to) + ", decisa " + chi_testo(i.by) + ". Motivo: " + i.reason + ".";
        if (!i.to) aperta(g);
        nota = "interruzione corretta: " + codici_di(v);
    }
    void chiudi_interruzione() {
        al_o_riapri();
        const Gruppo g = gruppo();
        if (!par.riapri) return chiudi_quelle_dal(g);
        const auto v = quelle_dal(g);
        kzero::LineInterruption i = *v.front().second;
        if (!i.to) non_ammessa(nome_interruzione(i) + " e' gia' aperta");
        i.confirmation = conferma(leggi(kzero::LineInputMode::Confirmation), g, "per riaprirla, cioe' annullare altri giorni,", i.from, std::nullopt);
        const Day finiva = *i.to;
        i.to.reset();
        i.to_reorganize.reset();
        periodo_nuovo(g, v, {i.from, i.to});
        scrivi_interruzioni(v, i, {"al", "conferma"}, "riaperta");
        u.titolo = "Interruzione riaperta (finiva il " + data(finiva) + "): " + codici_di(v) + ".";
        aperta(g);
        nota = "interruzione riaperta: " + codici_di(v);
    }
    // Rida' giorni alla corsa: mai il contrario. In un gruppo chi finiva gia' prima resta com'era (K-048).
    void chiudi_quelle_dal(const Gruppo& g) {
        const auto tutte = quelle_dal(g, true);
        std::vector<std::pair<Code, kzero::LineInterruption*>> v;
        std::vector<std::string> ferme;
        const bool una = std::all_of(tutte.begin(), tutte.end(), [&](const auto& x) { return x.second->to == tutte.front().second->to; });
        if (una && tutte.front().second->to) non_ammessa(nome_interruzione(*tutte.front().second) + " ha gia' la fine: per cambiarla kzero correggi-interruzione (\"al: ...\")");
        for (const auto& [c, i] : tutte) {
            if (i->to && *i->to <= *par.al) ferme.push_back(c + " (fino al " + data(*i->to) + ")");
            else v.push_back({c, i});
        }
        if (v.empty()) non_ammessa("finiscono gia' tutte prima: " + elenco_di(ferme));
        if (!ferme.empty()) u.informazioni.push_back("Finivano gia' prima, e restano com'erano: " + elenco_di(ferme) + ".");
        for (const auto& [c, i] : v) {
            kzero::LineInterruption nuova = *i;
            nuova.to = par.al;
            periodo_nuovo(g, {{c, i}}, {nuova.from, nuova.to});
            scrivi_interruzioni({{c, i}}, nuova, {"al"}, "chiusa");
        }
        u.corsa = v.size() == 1 ? v.front().first : Code();
        u.titolo = "Interruzione chiusa, l'ultimo giorno e' il " + data(*par.al) + ": " + codici_di(v) + ".";
        nota = "interruzione chiusa: " + codici_di(v);
    }
    void togli_interruzione() {
        const Gruppo g = gruppo();
        const auto v = quelle_dal(g, true);
        const std::string quali = codici_di(v);
        std::vector<Code> corse;
        for (const auto& [c, i] : v) {
            u.interruzioni.push_back({c, "tolta", Aperto{i->from, i->to}, std::nullopt, i->by, i->reason});
            corse.push_back(c);
            tolte.push_back({c, *i});
        }
        for (const Code& c : corse) {
            LineTrip& t = corsa_di(r, c);
            t.interruptions.erase(std::remove_if(t.interruptions.begin(), t.interruptions.end(), [&](const kzero::LineInterruption& i) { return i.from == *par.dal; }), t.interruptions.end());
            segna_tolta(c, {});
            r.removed.back().interruptions = {*par.dal};
            fermate.push_back(c);
        }
        if (corse.size() == 1) u.corsa = corse.front();
        u.titolo = "Interruzione dal " + data(*par.dal) + " tolta: " + quali + ". Quei giorni " + (corse.size() == 1 ? "la corsa gira" : "le corse girano") + " di nuovo.";
        nota = "interruzione tolta: " + quali;
    }

    // --- Le date aggiunte (K-046) ---

    std::vector<Day> giorni_scritti() const {
        std::set<Day> v;
        for (const std::string& x : kzero::righe::dividi(par.date, ';')) {
            if (x.empty()) continue;
            const auto d = kzero::day_from_text(x);
            if (!d) throw ErroreKZero(Errore::ValoreScrittoMale, "--date e' un elenco di giorni AAAA-MM-GG separati da \";\" (es. \"2026-12-13;2026-12-20\").");
            v.insert(*d);
        }
        if (v.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve almeno un giorno in --date.");
        return {v.begin(), v.end()};
    }
    // Con quale contenuto gira un giorno aggiunto, detto in chiaro.
    std::string con_cosa_gira(const LineTrip& t, const kzero::LineDay& x, Day d) const {
        if (x.deviation) return "il " + data(d) + " la corsa fa " + nome_deviazione(*x.deviation) + ", corsa " + x.deviation->trip;
        for (const LineDeviation* y : kzero::line_deviations_of(t, x.version->number))
            if (y->days && y->from <= d && (!y->to || d <= *y->to))
                return "il " + data(d) + " la corsa fa il percorso normale, non la deviazione " + std::to_string(y->number) + " (che vale solo: " + giorni_testo(*y->days) + "), corsa " + x.version->trip;
        return "il " + data(d) + " la corsa fa il percorso della versione " + std::to_string(x.version->number) + ", corsa " + x.version->trip;
    }
    void aggiungi_date() {
        LineTrip& t = corsa_di(r, par.corsa);
        const std::vector<Day> giorni = giorni_scritti();
        const kzero::LineInput in = leggi(kzero::LineInputMode::ExtraDays);
        if (!in.reason) non_ammessa("serve anche \"motivo: ...\" (perche' la corsa si fa in quei giorni; senza nomi di persone)");
        std::vector<std::string> contro;
        {
            const kzero::LineDays g(t, idx);
            for (Day d : giorni) {
                const kzero::LineDay x = g.on(d);
                if (!x.version) contro.push_back("il " + data(d) + " la corsa non ha nessuna versione");
                else if (x.interruption) contro.push_back("il " + data(d) + " c'e' " + nome_interruzione(*x.interruption) + ": prima si toglie una delle due");
                else if (x.extra) contro.push_back("il " + data(d) + " e' gia' una data aggiunta");
                else if (x.planned) contro.push_back("il " + data(d) + " la corsa gira gia'");
            }
        }
        if (!contro.empty()) non_ammessa("corsa " + t.code + ": " + elenco_di(contro, "; "));
        for (Day d : giorni) {
            kzero::LineExtraDay e;
            e.date = d;
            e.reason = *in.reason;
            e.mark = segno;
            t.extra_days.push_back(e);
        }
        const kzero::LineDays g(t, idx);
        std::vector<std::string> come;
        for (Day d : giorni) {
            const kzero::LineDay x = g.on(d);
            come.push_back(con_cosa_gira(t, x, d));
            u.date.push_back({t.code, d, "aggiunta", x.version->number, x.deviation ? x.deviation->number : 0});
            chi_quel_giorno(p, idx, x.deviation ? x.deviation->trip : x.version->trip, d, true, u);
        }
        u.corsa = t.code;
        u.titolo = "Corsa " + t.code + " (" + t.name + "), " + (giorni.size() == 1 ? "un giorno in piu'" : std::to_string(giorni.size()) + " giorni in piu'") + ": " + elenco_di(come, "; ") +
                   ". Motivo: " + *in.reason + ".";
        nota = "date aggiunte: " + t.code + ", " + std::to_string(giorni.size());
    }
    void togli_date() {
        LineTrip& t = corsa_di(r, par.corsa);
        const std::vector<Day> giorni = giorni_scritti();
        const LineTrip era = t;
        const kzero::LineDays prima(era, idx);
        std::vector<std::string> mancano, scritti;
        for (Day d : giorni) {
            const auto e = std::find_if(t.extra_days.begin(), t.extra_days.end(), [&](const kzero::LineExtraDay& x) { return x.date == d; });
            scritti.push_back(data(d));
            if (e == t.extra_days.end()) {
                mancano.push_back(data(d));
                continue;
            }
            t.extra_days.erase(e);
            const kzero::LineDay x = prima.on(d);
            u.date.push_back({t.code, d, "tolta", x.version ? x.version->number : 0, x.deviation ? x.deviation->number : 0});
            if (x.version && !x.planned) chi_quel_giorno(p, idx, x.deviation ? x.deviation->trip : x.version->trip, d, false, u);
            if (x.planned) u.informazioni.push_back("Il " + data(d) + " la corsa gira lo stesso: e' uno dei suoi giorni.");
        }
        if (!mancano.empty()) non_trovata("La corsa di linea " + t.code + " non ha queste date aggiunte: " + elenco_di(mancano));
        // S7: una deviazione che girava solo in quei giorni non avrebbe piu' niente.
        for (const LineTripVersion& v : t.versions)
            for (const LineDeviation* d : kzero::line_deviations_of(t, v.number))
                if (giorni_della_deviazione(era, v, *d, idx) > 0 && giorni_della_deviazione(t, v, *d, idx) == 0)
                    non_ammessa("senza quelle date " + nome_deviazione(*d) + " della corsa " + t.code + " non avrebbe piu' nessun giorno in cui la corsa gira: prima togliere la deviazione (kzero "
                                "togli-deviazione --corsa " + t.code + " --deviazione " + std::to_string(d->number) + ")");
        segna_tolta(t.code, {});
        r.removed.back().extra_days = giorni;
        u.corsa = t.code;
        u.titolo = "Corsa " + t.code + " (" + t.name + "): " + (giorni.size() == 1 ? "tolta la data aggiunta del " : "tolte le date aggiunte ") + elenco_di(scritti) + ".";
        nota = "date aggiunte tolte: " + t.code + ", " + std::to_string(giorni.size());
    }

    void segna_tolta(const Code& c, std::vector<int> versioni) {
        kzero::RemovedLine x;
        x.code = c;
        x.versions = std::move(versioni);
        x.mark = segno;
        r.removed.push_back(std::move(x));
    }
    // "togli --versione" non porta mai via dei cambi temporanei: le deviazioni della versione e, se e' l'unica (con lei se ne va la corsa), anche le
    // interruzioni e le date aggiunte. Li toglie tutti solo chi toglie la corsa o la linea intera.
    void rifiuta_con_cambi_temporanei(const LineTrip& t, int numero) const {
        const bool unica = t.versions.size() == 1;
        std::vector<std::string> quali, comandi;
        for (const LineDeviation* d : kzero::line_deviations_of(t, numero)) {
            quali.push_back(nome_deviazione(*d));
            comandi.push_back("kzero togli-deviazione --corsa " + t.code + " --deviazione " + std::to_string(d->number));
        }
        if (unica) {
            for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(t)) {
                quali.push_back(nome_interruzione(*i));
                comandi.push_back("kzero togli-interruzione --corse " + t.code + " --dal " + data(i->from));
            }
            std::vector<std::string> date;
            for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t)) {
                date.push_back(data(e->date));
                quali.push_back("la data aggiunta del " + date.back());
            }
            if (!date.empty()) comandi.push_back("kzero togli-date-corsa --corsa " + t.code + " --date \"" + elenco_di(date, ";") + "\"");
        }
        if (quali.empty()) return;
        const std::string versione = "la versione " + std::to_string(numero);
        const bool una = quali.size() == 1;
        non_ammessa((unica ? versione + " e' l'unica della corsa " + t.code + ", e con lei se ne andrebbero anche i cambi temporanei della corsa: "
                           : versione + " della corsa " + t.code + " ha " + (una ? "una deviazione, che senza di lei non direbbe" : "delle deviazioni, che senza di lei non direbbero") +
                                 " piu' niente: ") +
                    elenco_di(quali) + ". Due strade: " + (unica ? "toglierli" : una ? "toglierla" : "toglierle") + " prima (" + elenco_di(comandi, "; ") +
                    ") e ripetere il comando, oppure togliere la corsa intera, con " + (unica ? "" : "le altre versioni e ") + "tutti i suoi cambi temporanei (kzero togli-corsa-linea --corsa " +
                    t.code + ", senza --versione)");
    }
    // Toglie le versioni indicate, con le loro deviazioni; se restano senza versioni, la corsa intera, con tutti i suoi cambi temporanei.
    void togli_versioni(const Code codice, std::vector<int> numeri) {
        LineTrip& t = corsa_di(r, codice);
        const LineTrip com_era = t;
        const auto quella = [&](int n) { return *std::find_if(com_era.versions.begin(), com_era.versions.end(), [&](const LineTripVersion& v) { return v.number == n; }); };
        const bool intera = numeri.size() == t.versions.size();
        for (int n : numeri) u.versioni.push_back({codice, n, "tolta", quella(n).valid, std::nullopt, quella(n).trip});
        if (intera) {
            r.trips.erase(std::find_if(r.trips.begin(), r.trips.end(), [&](const LineTrip& x) { return x.code == codice; }));
        } else {
            std::sort(numeri.begin(), numeri.end(), [&](int a, int b) { return quella(a).valid.from > quella(b).valid.from; });   // dall'ultima
            for (int n : numeri) togli_versione(r, t, n, numeri);
            t.deviations.erase(std::remove_if(t.deviations.begin(), t.deviations.end(),
                                              [&](const LineDeviation& d) { return std::find(numeri.begin(), numeri.end(), d.version) != numeri.end(); }),
                               t.deviations.end());
            for (const LineTripVersion& v : t.versions)
                if (const LineTripVersion prima = quella(v.number); prima.valid.to != v.valid.to) {
                    toccate.insert({codice, v.number});
                    u.versioni.push_back({codice, v.number, "allungata", prima.valid, v.valid, v.trip});
                }
        }
        std::sort(numeri.begin(), numeri.end());
        segna_tolta(codice, numeri);
        kzero::RemovedLine& via = r.removed.back();
        for (const LineDeviation& d : com_era.deviations)
            if (std::find(numeri.begin(), numeri.end(), d.version) != numeri.end()) via.deviations.push_back(d.number);
        if (intera) {   // le interruzioni e le date sono della corsa, non della versione
            for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(com_era)) via.interruptions.push_back(i->from);
            for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(com_era)) via.extra_days.push_back(e->date);
        }
        std::vector<std::string> insieme;
        const auto conta = [&](std::size_t n, const char* una, const char* tante) {
            if (n) insieme.push_back(std::to_string(n) + " " + (n == 1 ? una : tante));
        };
        conta(via.deviations.size(), "deviazione", "deviazioni");
        conta(via.interruptions.size(), "interruzione", "interruzioni");
        conta(via.extra_days.size(), "data aggiunta", "date aggiunte");
        if (!insieme.empty()) u.informazioni.push_back((intera ? "Con la corsa " + codice : "Con quelle versioni della corsa " + codice) + " se ne vanno anche i suoi cambi temporanei: " + elenco_di(insieme) + ".");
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
        if (una_versione) rifiuta_con_cambi_temporanei(t, par.versione);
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
        segna_tolta(l.code, std::vector<int>());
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
        segna_tolta(par.lotto, std::vector<int>());
        u.lotto = par.lotto;
        u.titolo = "Lotto " + par.lotto + ": tolto dal registro." +
                   (std::any_of(p.lots.begin(), p.lots.end(), [&](const kzero::ServiceLot& g) { return g.code == par.lotto; })
                        ? std::string(" Il gruppo di servizi in gruppi_servizi.json resta: ha servizi che non sono linee.")
                        : std::string());
        nota = "lotto tolto: " + par.lotto;
    }
};

// I comandi che cambiano quello che la corsa fa in certi giorni: i turni la seguono (K-049).
bool i_turni_seguono(Azione a) {
    return a == Azione::Cambia || a == Azione::CorreggiVersione || a == Azione::TogliVersione || a == Azione::DeviazioneNuova || a == Azione::DeviazioneCorretta || a == Azione::DeviazioneChiusa ||
           a == Azione::DeviazioneRiaperta || a == Azione::DeviazioneTolta;
}
// D4 (supervisore, 1/1/2027): un errore nato dai turni che seguono ferma il comando. Lo sono tutti quelli dei controlli sui turni (K-CTR-054 ... 087 e dal 256 in poi: un pezzo, un
// accavallamento, una persona o un mezzo in due posti, un'assegnazione): nel dubbio ci si ferma. Gli altri errori nuovi seguono la regola del K-045.
bool nasce_dai_turni(const kzero::Problem& p) {
    const DefinizioneControllo& d = definizione_controllo(p.check);
    const int n = std::stoi(d.codice.substr(d.codice.rfind('-') + 1));
    return !d.piano && ((n >= 54 && n <= 87) || n >= 256);
}
std::string valore(const kzero::Problem& p, const char* nome) {
    for (const kzero::Param& x : p.params)
        if (x.name == nome) return x.text;
    return std::string();
}
// La strada di un errore nato dai turni: l'assegnazione del singolo giorno, se viene da li'; se no il turno che non la fa. Solo quello che si puo' fare davvero.
std::string strada_dei_turni(const std::vector<kzero::Problem>& tutti, const Lettura& nuova, const seguono::Esito& e, const Visibilita& vista, bool in_coda = false) {
    std::vector<kzero::Problem> errori;   // un errore riservato si conta soltanto: nemmeno la strada dice di quale turno e' (K-014)
    for (const std::size_t i : problemi_mostrati(tutti, tutti_i_controlli(), nuova, vista).mostrati) errori.push_back(tutti[i]);
    std::map<Code, std::set<Day>> assegnazioni;
    std::set<Code> nominati;
    for (const kzero::Problem& p : errori) {
        for (const char* chi : {"turno", "altro"})
            if (const Code c = valore(p, chi); !c.empty()) nominati.insert(c);
        for (const kzero::Param& x : p.params)
            if (x.kind == kzero::Param::Kind::Date && !valore(p, "turno").empty()) assegnazioni[valore(p, "turno")].insert(static_cast<Day>(x.number));
    }
    std::vector<std::string> v;
    for (const auto& [turno, giorni] : assegnazioni) {
        std::set<Day> sue;
        for (const kzero::DayAssignment& a : nuova.pacchetto.day_assignments)
            if (a.shift.code == turno && giorni.count(a.date)) sue.insert(a.date);
        if (!sue.empty())
            v.push_back("il turno " + turno + " ha " + (sue.size() == 1 ? "un'assegnazione" : "delle assegnazioni") + " del singolo giorno, " + ritorni::giorni_testo(sue) +
                        ": prima cambiarl" + (sue.size() == 1 ? "a o toglierla" : "e o toglierle") + " (assegnazioni.json: kzero esporta, la modifica, kzero richiudi), poi ripetere questo comando");
    }
    std::set<Code> dette;
    for (const seguono::Voce& x : e.voci)
        if (x.aggiunta && !x.non_la_fa && (nominati.empty() || nominati.count(x.turno)) && dette.insert(x.turno).second)
            v.push_back("se il turno " + x.turno + " non puo' farla, lo stesso comando con in piu' la riga \"turno " + x.turno + ": non la fa\": la linea si scrive, e la corsa si da' poi a un altro turno");
    if (in_coda) return v.empty() ? "" : "; oppure " + elenco_di(v, "; oppure ");
    return v.empty() ? "" : " Come fare: " + elenco_di(v, "; oppure ") + ".";
}

// Un salto del mezzo (K-CTR-256) di un turno che segue, in un giorno in cui quel turno prima non ne aveva: chi c'era gia' non ferma.
std::vector<kzero::Problem> salti_nuovi(const std::vector<kzero::Problem>& salti, const Lettura& vecchia, const seguono::Esito& e) {
    std::map<Code, std::set<Day>> seguono_, gia;
    for (const seguono::Voce& x : e.voci)
        if (!x.non_la_fa) seguono_[x.turno].insert(x.giorni.begin(), x.giorni.end());
    for (const kzero::VehicleJump& j : kzero::vehicle_jumps(kzero::Planner(vecchia.pacchetto))) {
        gia[j.shift->code].insert(j.days.begin(), j.days.end());
        if (j.other) gia[j.other->code].insert(j.days.begin(), j.days.end());
    }
    std::vector<kzero::Problem> v;
    for (kzero::Problem p : salti) {
        bool nuovo = false;
        for (kzero::Param& x : p.params) {
            if (x.kind != kzero::Param::Kind::Days) continue;
            x.days.erase(std::remove_if(x.days.begin(), x.days.end(), [&](Day d) {
                bool suo = false, c_era = false;
                for (const char* chi : {"turno", "altro"})
                    if (const Code t = valore(p, chi); !t.empty()) {
                        suo = suo || (seguono_.count(t) && seguono_.at(t).count(d));
                        c_era = c_era || (gia.count(t) && gia.at(t).count(d));
                    }
                return !suo || c_era;
            }), x.days.end());
            nuovo = nuovo || !x.days.empty();
        }
        if (nuovo) v.push_back(std::move(p));
    }
    return v;
}
// La riga da completare per ogni salto: il viaggio dal posto dov'e' il mezzo a quello dove dovrebbe essere.
std::string righe_dei_salti(const std::vector<kzero::Problem>& salti) {
    std::vector<std::string> v;
    for (const kzero::Problem& p : salti)
        if (const std::string r = "\"turno " + valore(p, "turno") + ": aggiungi attivita: TIPO / " + valore(p, "da") + " / verso " + valore(p, "a") + " / HH:MM-HH:MM / km vuoti KM\""; std::find(v.begin(), v.end(), r) == v.end())
            v.push_back(r);
    return elenco_di(v, "; ");
}
// Il salto al capo di un turno: in quei giorni il turno comincia, o finisce, da un'altra parte. Il comando pronto per scriverlo, da fare prima di ripetere questo; vuoto: nessun salto e' a un
// capo (dentro il turno, o dove il mezzo passa da un turno all'altro, il posto scritto nel turno non c'entra).
std::string capi_dei_turni(const std::vector<kzero::Problem>& salti, const Lettura& vecchia, const kzero::LineRegister& registro, const seguono::Esito& e) {
    std::map<Code, std::map<Day, std::set<std::string>>> per_turno;
    for (const kzero::Problem& p : salti) {
        const bool fine = p.variant == static_cast<int>(kzero::VehicleJump::Kind::End),
                   inizio = p.variant == static_cast<int>(kzero::VehicleJump::Kind::Inside) && valore(p, "dopo") == kzero::kAtShiftStart;
        if (!fine && !inizio) continue;
        const std::string riga = fine ? "fine: " + valore(p, "da") : "inizio: " + valore(p, "a");
        for (const kzero::Param& x : p.params)
            if (x.kind == kzero::Param::Kind::Days)
                for (Day d : x.days) per_turno[valore(p, "turno")][d].insert(riga);
    }
    if (per_turno.empty()) return "";
    const kzero::Planner piano(vecchia.pacchetto);
    // Il cambio non finisce: l'ultima versione della corsa, o una deviazione aperta.
    const auto senza_fine = [&](const Code& corsa) {
        for (const LineTrip& t : registro.trips) {
            for (const LineDeviation& d : t.deviations)
                if (d.trip == corsa) return !d.to;
            for (const LineTripVersion& v : t.versions)
                if (v.trip == corsa) return std::none_of(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& y) { return y.valid.from > v.valid.to; });
        }
        return false;
    };
    std::vector<std::string> comandi;
    for (const auto& [turno, giorni] : per_turno) {
        bool aperto = false;
        for (const seguono::Voce& x : e.voci) aperto = aperto || (x.turno == turno && !x.non_la_fa && senza_fine(x.corsa));
        turno_giorni::RighePerGiorno righe;
        for (const auto& [d, r] : giorni) righe[d] = {r.begin(), r.end()};
        if (const std::string c = turno_giorni::cambia(piano, turno, righe, false, aperto); !c.empty()) comandi.push_back(c);
    }
    return elenco_di(comandi, "; e ");
}
// Dopo il comando sul turno le sue versioni hanno numeri nuovi: una riga "turno T versione N" scritta qui non varrebbe piu'.
std::string con_che_righe(const std::vector<kzero::Problem>& salti, const seguono::Divise& righe) {
    std::set<Code> con_versione;
    for (const kzero::Problem& p : salti) {
        const Code t = valore(p, "turno");
        for (const seguono::Riga& r : righe.turni)
            if (r.turno == t && r.versione) con_versione.insert(t);
        for (const seguono::RigaDellAttivita& r : righe.attivita)
            if (r.turno == t && r.versione) con_versione.insert(t);
    }
    if (con_versione.empty()) return "com'e'";
    return "con le righe del turno " + elenco_di({con_versione.begin(), con_versione.end()}) + " scritte una volta sola e senza \"versione N\" (le sue versioni avranno un numero nuovo)";
}
// Una proposta si fa solo se, scritta, non nascono errori: se tocca un altro turno della stessa persona o dello stesso mezzo, niente proposta e il perche'.
void proposte_che_reggono(std::vector<attorno::Situazione>& s, const Lettura& vecchia, const Lettura& con_le_proposte, const Visibilita& vista) {
    if (std::all_of(s.begin(), s.end(), [](const attorno::Situazione& x) { return x.proposta.empty(); })) return;
    std::vector<kzero::Problem> v;
    for (kzero::Problem& x : problemi_nuovi(vecchia, con_le_proposte, false))
        if (nasce_dai_turni(x)) v.push_back(std::move(x));
    if (v.empty()) return;
    const ProblemiMostrati f = problemi_mostrati(v, tutti_i_controlli(), con_le_proposte, vista);
    const auto senza = [](attorno::Situazione& x, const std::string& perche) {
        x.proposta.clear();
        x.orari.clear();
        x.perche_no = perche;
    };
    for (attorno::Situazione& x : s) {
        if (x.proposta.empty()) continue;
        if (f.errori_riservati) {   // non si dice di quale turno e' (K-014)
            senza(x, "con gli orari spostati nascerebbe un errore sui dati particolari (salute): quale, con --includi-dati-particolari");
            continue;
        }
        for (const std::size_t k : f.mostrati)
            if (valore(v[k], "turno") == x.turno || valore(v[k], "altro") == x.turno) {
                std::string perche = "anche spostando quello che c'e' attorno non torna: " + problemi_di_un_rifiuto({v[k]}, con_le_proposte, vista);
                while (!perche.empty() && perche.back() == '.') perche.pop_back();
                senza(x, perche);
                break;
            }
    }
}
bool con_ingresso(Azione a);
// I comandi che leggono le righe dei turni solo se lo si chiede.
std::string solo_con_righe(Azione a) { return con_ingresso(a) ? "" : ". Questo comando legge le righe solo con --righe"; }

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& tutte_le_righe) {
    if (!vecchia.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    const bool seguono_i_turni = i_turni_seguono(azione);
    seguono::Divise righe;
    if (seguono_i_turni) {
        try {
            righe = seguono::dividi(tutte_le_righe);
        } catch (const turni::RigaSbagliata& e) {
            throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(e.riga) + ": " + e.what() + ". Niente e' cambiato.");
        }
    } else {
        righe.linea = tutte_le_righe;
        for (std::size_t k = 0; k < tutte_le_righe.size(); ++k) righe.numeri.push_back(static_cast<int>(k) + 1);
    }
    if (seguono_i_turni && !con_ingresso(azione) && !righe.linea.empty())
        throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(righe.numeri.front()) + ": questo comando legge solo le righe dei turni (es. \"turno T-1: non la fa\"). Niente e' cambiato.");
    Comando c(vecchia, par, righe.linea, righe.numeri);
    // Un registro cambiato a mano che non torna: prima si rimette com'era, se no i comandi ragionerebbero su dati sbagliati.
    {
        std::vector<kzero::Problem> v;
        kzero::check_line_register(vecchia.pacchetto, c.idx, v);
        for (const kzero::Problem& x : v)
            if (x.check == kzero::Check::LineRegisterInvalid || x.where.file == linee::kFile)
                non_ammessa("il registro delle linee ha un errore (" + problemi_di_un_rifiuto({x}, vecchia, accesso::classi_chieste(par)) + ")");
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
        case Azione::DeviazioneNuova: c.nuova_deviazione(); break;
        case Azione::DeviazioneCorretta: c.correggi_deviazione(); break;
        case Azione::DeviazioneChiusa:
        case Azione::DeviazioneRiaperta: c.chiudi_deviazione(); break;
        case Azione::DeviazioneTolta: c.togli_deviazione(); break;
        case Azione::InterruzioneScritta: c.interrompi(); break;
        case Azione::InterruzioneCorretta: c.correggi_interruzione(); break;
        case Azione::InterruzioneChiusa:
        case Azione::InterruzioneRiaperta: c.chiudi_interruzione(); break;
        case Azione::InterruzioneTolta: c.togli_interruzione(); break;
        case Azione::DateAggiunte: c.aggiungi_date(); break;
        case Azione::DateTolte: c.togli_date(); break;
    }
    Uscita& u = c.u;
    codici_degli_elementi(c.r, vecchia.pacchetto);
    {   // K-048: un preavviso su una corsa, una linea o un lotto che non c'e' piu' si perderebbe in silenzio
        std::set<Code> via;
        for (const LineTrip& t : vecchia.pacchetto.line_register.trips)
            if (!c.r.trip(t.code)) via.insert(t.code);
        for (const ServiceLine& l : vecchia.pacchetto.line_register.lines)
            if (!c.r.line(l.code)) via.insert(l.code);
        for (const kzero::LineLot& l : vecchia.pacchetto.line_register.lots)
            if (!c.r.lot(l.code)) via.insert(l.code);
        if (const std::string n = preavvisi::chi_nomina(vecchia.pacchetto, via); !n.empty()) non_ammessa(n);
    }
    const bool ridanno = azione == Azione::InterruzioneTolta || azione == Azione::InterruzioneChiusa || azione == Azione::InterruzioneCorretta;
    if (ridanno) {   // K-048: torna tutto quello che e' libero; il resto resta fermo, scritto "da riorganizzare"
        u.ritorno = ritorni::rimetti(vecchia, c.r, c.segno);
        c.r = u.ritorno.registro;
        std::map<Code, std::set<std::pair<Day, Day>>> restano;
        for (const auto& [quali, stato] : {std::make_pair(&u.ritorno.trattenute, "da_riorganizzare"), std::make_pair(&u.ritorno.passate, "resta_annullata")})
            for (const ritorni::Trattenuta& x : *quali)
                for (const kzero::LineInterruption& i : c.r.trip(x.giro.corsa)->interruptions)
                    if (i.covers(x.giro.giorno) && restano[x.giro.corsa].insert({i.from, *i.to}).second)
                        u.interruzioni.push_back({x.giro.corsa, stato, std::nullopt, Aperto{i.from, i.to}, i.by, i.reason});
        const bool occupati = !u.ritorno.trattenute.empty(), passati = !u.ritorno.passate.empty();
        if (occupati || passati) {
            for (const char* x : {" Quei giorni la corsa gira di nuovo.", " Quei giorni le corse girano di nuovo."})   // non tutti
                if (const std::size_t i = u.titolo.find(x); i != std::string::npos) u.titolo.erase(i, std::string(x).size());
            const std::string restano_ = std::string(occupati ? "restano da riorganizzare (vedi sopra)" : "") + (occupati && passati ? "; " : "") +
                                         (passati ? "quelli gia' passati in cui il posto era occupato restano annullati (vedi sotto)" : "");
            u.titolo += (u.ritorno.tornate.empty() ? " Ma nessun giorno puo' tornare: " : occupati ? " Tornano i giorni liberi; quelli occupati " : " Tornano i giorni liberi; ") + restano_ + ".";
        }
        if (azione == Azione::InterruzioneTolta) u.lasciarli = c.lasciare_i_passati(u.ritorno);
    }
    verifica(c.r, vecchia.pacchetto, c.idx, c.toccate);
    verifica_deviazioni(c.r, c.idx, c.toccate, azione == Azione::Fine, u);
    fine_spostata(vecchia.pacchetto.line_register, c.r, u);
    senza_versione(vecchia.pacchetto.line_register, c.r, u);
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
    if (const std::vector<std::string> chi = usati(vecchia.pacchetto, via, prima, seguono_i_turni); !chi.empty())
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
        chi_la_usa(vecchia.pacchetto, c.idx, s.vecchia, nuova, s.giorni, u);
    }
    // I cambi temporanei: chi ha la corsa della versione, chi resta fermo.
    for (DeviazioneToccata& x : u.deviazioni)
        if (x.elemento.empty())
            for (const LineDeviation& d : c.r.trip(x.corsa)->deviations)
                if (d.number == x.numero) x.elemento = d.trip;
    for (const Comando::Deviata& x : c.deviate) {
        const LineTrip& t = *c.r.trip(x.corsa);
        const kzero::LineDays giorni(t, c.idx);
        for (const LineDeviation& d : t.deviations) {
            if (d.number != x.numero) continue;
            const LineTripVersion& v = *kzero::line_version(t, d.version);
            const DateRange suoi = kzero::line_deviation_range(v, d);
            std::set<Day> quando;
            for (Day g = suoi.from; g <= suoi.to; ++g)
                if (const kzero::LineDay y = giorni.on(g); y.deviation == &d && y.runs()) quando.insert(g);
            chi_devia(vecchia.pacchetto, c.idx, v.trip, kzero::line_deviation_as_version(v, d), d.number, quando, u);
        }
    }
    Calcolo out;
    out.vecchia = vecchia;
    // Quello che e' scritto a mano nei calendari del registro (linee_a_mano.hpp): resta, l'ha deciso il comando, o ci si ferma.
    std::map<std::string, JsonDati> documenti = linee::documenti_dopo(vecchia, vecchia.pacchetto.line_register, c.r);
    out.nuova = schede::con_documenti(vecchia, documenti);
    linee::ComandoAMano a_mano;
    a_mano.tiene = azione == Azione::InterruzioneScritta || azione == Azione::DateAggiunte;
    a_mano.corregge = azione == Azione::DeviazioneCorretta || azione == Azione::DeviazioneChiusa || azione == Azione::DeviazioneRiaperta ? u.deviazione : 0;
    a_mano.cosa = u.cosa;
    if (const std::map<Code, JsonDati> restano = linee::da_tenere(vecchia, out.nuova, a_mano); !restano.empty()) {
        JsonDati calendari = out.nuova.documenti.at("calendari.json");
        for (JsonDati& x : calendari.at("calendari"))
            if (const auto k = restano.find(x.at("codice").get<std::string>()); k != restano.end()) x = k->second;
        documenti["calendari.json"] = std::move(calendari);
        out.nuova = schede::con_documenti(vecchia, documenti);
    }
    linee::AMano detto = linee::scritto_a_mano(vecchia, out.nuova, a_mano);
    if (!detto.rifiuto.empty()) non_ammessa(detto.rifiuto);
    u.informazioni.insert(u.informazioni.end(), std::make_move_iterator(detto.informazioni.begin()), std::make_move_iterator(detto.informazioni.end()));
    if (seguono_i_turni) {   // K-049: la linea e i turni insieme, o niente
        try {
            u.seguono = seguono::segui(vecchia, out.nuova, righe.turni, c.segno);
        } catch (const seguono::Ferma& e) {
            throw ErroreKZero(e.scelta ? Errore::TurniChiedonoUnaScelta : Errore::LineaNonAmmessa,
                              std::string(e.scelta ? "Linee e turni non scritti: " : "Linee non scritte: ") + e.what() + (e.scelta ? solo_con_righe(azione) : "") + ". Niente e' cambiato.");
        }
        if (u.seguono.documento) {
            documenti[turni::kFile] = *u.seguono.documento;
            out.nuova = schede::con_documenti(vecchia, documenti);
        }
        attorno::Esito orari;   // gli orari attorno alla corsa (punto 2)
        try {
            orari = attorno::sistema(vecchia, out.nuova, u.seguono, righe, c.segno);
        } catch (const seguono::Ferma& e) {
            throw ErroreKZero(Errore::LineaNonAmmessa, std::string("Linee non scritte: ") + e.what() + ". Niente e' cambiato.");
        } catch (attorno::Ferma& e) {
            documenti[turni::kFile] = e.con_le_proposte;
            proposte_che_reggono(e.situazioni, vecchia, schede::con_documenti(vecchia, documenti), accesso::classi_chieste(par));
            throw ErroreKZero(Errore::TurniChiedonoUnaScelta, attorno::rifiuto(e.situazioni, !con_ingresso(azione)));
        }
        u.orari = attorno::per_voce(orari, u.seguono);
        if (orari.documento) {
            documenti[turni::kFile] = *orari.documento;
            out.nuova = schede::con_documenti(vecchia, documenti);
        }
        seguono::che_cosa_resta(u.seguono, out.nuova.pacchetto);
    }
    const kzero::Index nidx(out.nuova.pacchetto);
    giorno_per_giorno(vecchia.pacchetto.line_register, out.nuova.pacchetto.line_register, c.idx, nidx, segno_data(par), u);
    for (const LineTrip& t : out.nuova.pacchetto.line_register.trips)
        for (const LineTripVersion& v : t.versions)
            if (std::any_of(u.versioni.begin(), u.versioni.end(), [&](const VersioneToccata& x) {
                    return x.corsa == t.code && x.numero == v.number && std::string(x.stato) != "accorciata";
                }))
                base_piu_corta(t, v, nidx, u);
    // Gli errori nuovi: "correggi" e "togli" si fermano per quelli nei dati, mai per quelli del piano (D1).
    std::vector<kzero::Problem> salti;   // K-049: il mezzo che non e' piu' dove deve, in un turno che segue (K-CTR-256)
    for (kzero::Problem& x : problemi_nuovi(vecchia, out.nuova, seguono_i_turni))
        if (definizione_controllo(x.check).livello == Livello::Errore) u.errori.push_back(std::move(x));
        else if (x.check == kzero::Check::ShiftVehicleJump) salti.push_back(std::move(x));
    if (!salti.empty()) salti = salti_nuovi(salti, vecchia, u.seguono);
    const bool si_ferma = azione == Azione::CorreggiVersione || azione == Azione::CorreggiCorsa || azione == Azione::CorreggiLinea || azione == Azione::TogliLinea ||
                          azione == Azione::TogliVersione || azione == Azione::TogliCorsa || azione == Azione::LottoTolto || azione == Azione::DeviazioneCorretta ||
                          azione == Azione::DeviazioneTolta || ridanno || azione == Azione::DateTolte;
    if (const std::vector<kzero::Problem> v = u.errori_nei_dati(); ridanno && !v.empty()) {   // K-048: un errore che non si lega a una corsa e a un giorno
        std::vector<std::string> quali;
        for (const Code& x : c.fermate) quali.push_back(x);
        throw ErroreKZero(Errore::ErroriNuoviNelPacchetto, "ANCORA ANNULLATE: " + elenco_di(quali) + ". Nessuno le fa: il comando non le ha rimesse, perche' il pacchetto avrebbe " +
                                                              std::string(v.size() == 1 ? "un errore nuovo" : "degli errori nuovi") + ", e kzero giornata si fermerebbe. " +
                                                              problemi_di_un_rifiuto(v, out.nuova, accesso::classi_chieste(par)) + " Prima sistemare quello, poi ripetere il comando. Niente e' cambiato.");
    }
    if (seguono_i_turni) {
        std::vector<kzero::Problem> v;
        for (const kzero::Problem& x : u.errori_nei_dati())
            if (nasce_dai_turni(x)) v.push_back(x);
        const std::string capi = v.empty() && !salti.empty() ? capi_dei_turni(salti, vecchia, out.nuova.pacchetto.line_register, u.seguono) : "";
        if (v.empty() && !salti.empty())
            throw ErroreKZero(Errore::TurniChiedonoUnaScelta, "Linee e turni non scritti: il mezzo era al posto giusto e adesso no. " + problemi_di_un_rifiuto(salti, out.nuova, accesso::classi_chieste(par)) +
                                                                  " Come fare: " + (capi.empty() ? "nello stesso comando scrivere il viaggio che ci va" : "se il mezzo ci va davvero, nello stesso comando scrivere il viaggio") + ", con le ore e i km veri (" + righe_dei_salti(salti) + ")" +
                                                                  (capi.empty() ? "" : "; oppure, se in quei giorni il turno comincia o finisce da un'altra parte, prima scriverlo nel turno (" + capi + "), poi ripetere questo comando " + con_che_righe(salti, righe)) + strada_dei_turni(salti, out.nuova, u.seguono, accesso::classi_chieste(par), true) + solo_con_righe(azione) + ". Niente e' cambiato.");
        if (!v.empty())
            throw ErroreKZero(Errore::ErroriNuoviNelPacchetto, "Linee e turni non scritti: con questo cambio nei turni " + std::string(v.size() == 1 ? "nascerebbe un errore" : "nascerebbero degli errori") +
                                                                  ", e kzero giornata si fermerebbe. " + problemi_di_un_rifiuto(v, out.nuova, accesso::classi_chieste(par)) +
                                                                  strada_dei_turni(v, out.nuova, u.seguono, accesso::classi_chieste(par)) + (con_ingresso(azione) ? "" : " Questo comando legge le righe solo con --righe.") + " Niente e' cambiato.");
    }
    if (const std::vector<kzero::Problem> v = u.errori_nei_dati(); si_ferma && !v.empty())
        throw ErroreKZero(Errore::ErroriNuoviNelPacchetto, "Linee non scritte: il pacchetto avrebbe " + std::string(v.size() == 1 ? "un errore nuovo" : "degli errori nuovi") +
                                                              ", e kzero giornata si fermerebbe. " + problemi_di_un_rifiuto(v, out.nuova, accesso::classi_chieste(par)) +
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
        // Quello che e' aperto lo dice gia' il comando, con il comando per chiuderlo.
        if (x.check != kzero::Check::LineTemporaryOpen && c.toccate.count({corsa, versione})) u.avvisi.push_back(x);
    }
    if (ridanno) {
        u.da_fare = ritorni::da_fare(u.ritorno, out.nuova, segno_data(par), accesso::classi_chieste(par));
        // Solo giorni passati che non possono tornare: il comando non farebbe niente, e non si dice che l'ha fatto.
        if (azione != Azione::InterruzioneCorretta && !u.ritorno.passate.empty() && u.ritorno.tornate.empty() && u.ritorno.trattenute.empty() && !u.cambiate.quante)
        {
            std::string x = ritorni::passate_testo(u.da_fare);
            std::replace(x.begin(), x.end(), '\n', ' ');
            while (!x.empty() && (x.back() == ' ' || x.back() == '.')) x.pop_back();
            non_ammessa("nessuno di quei giorni puo' tornare. " + x);
        }
    }
    // Le corse che adesso nessuno fa, e prima si': per prima cosa nell'uscita.
    if (seguono_i_turni) u.da_fare = ritorni::nessuno_le_fa(vecchia, out.nuova, u.seguono.linee, segno_data(par), accesso::classi_chieste(par));
    if (!c.fermate.empty()) chi_ha_le_annullate(vecchia, out.nuova, accesso::classi_chieste(par), u);
    u.ristampa = ristampa::cosa_cambia(vecchia, out.nuova, segno_data(par));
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

Json aperto_json(const std::optional<Aperto>& x) { return x ? Json{{"dal", data(x->dal)}, {"al", x->al ? Json(data(*x->al)) : Json(nullptr)}} : Json(nullptr); }

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Uscita& u = c.u;
    const bool cambia_o_correggi = u.azione == Azione::Cambia || u.azione == Azione::CorreggiVersione || u.azione == Azione::DeviazioneCorretta;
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
        j["deviazione"] = u.deviazione ? Json(u.deviazione) : Json(nullptr);
        j["lotto"] = u.lotto.empty() ? Json(nullptr) : Json(u.lotto);
        j["cosa_cambia"] = u.cosa;
        Json v = Json::array();
        for (const VersioneToccata& x : u.versioni)
            v.push_back({{"corsa", x.corsa}, {"versione", x.numero}, {"stato", x.stato}, {"prima", periodo_json(x.prima)}, {"dopo", periodo_json(x.dopo)}, {"elemento", x.elemento}});
        j["versioni"] = v;
        Json dj = Json::array(), ij = Json::array(), gj = Json::array(), sj = Json::array();
        for (const DeviazioneToccata& x : u.deviazioni)
            dj.push_back({{"corsa", x.corsa}, {"deviazione", x.numero}, {"versione", x.versione}, {"stato", x.stato}, {"prima", aperto_json(x.prima)}, {"dopo", aperto_json(x.dopo)},
                          {"elemento", x.elemento}});
        for (const InterruzioneToccata& x : u.interruzioni)
            ij.push_back({{"corsa", x.corsa}, {"stato", x.stato}, {"prima", aperto_json(x.prima)}, {"dopo", aperto_json(x.dopo)}, {"decisa_da", chi_codice(x.chi)}, {"motivo", x.motivo}});
        for (const DataToccata& x : u.date)
            gj.push_back({{"corsa", x.corsa}, {"data", data(x.data)}, {"stato", x.stato}, {"versione", x.versione ? Json(x.versione) : Json(nullptr)},
                          {"deviazione", x.deviazione ? Json(x.deviazione) : Json(nullptr)}});
        for (const Saltata& x : u.saltate) sj.push_back({{"corsa", x.corsa}, {"perche", x.perche}, {"interruzione", aperto_json(x.interruzione)}});
        j["si_deve_fare_e_nessuno_la_fa"] = ritorni::allarmi_json(u.da_fare);
        j["passi"] = u.da_fare.passi;
        j["restano_annullate"] = ritorni::passate_json(u.da_fare);
        j["per_lasciare_annullati_i_giorni_passati"] = scritto ? std::vector<std::string>() : u.lasciarli;
        j["torna"] = ristampa::tornano_json(u.ristampa);
        j["deviazioni"] = dj;
        j["interruzioni"] = ij;
        j["date"] = gj;
        j["corse_saltate"] = sj;
        j["giornate_cambiate"] = giornate_json(u.cambiate);
        j["giornate_tolte"] = giornate_json(u.tolte);
        j["giornate_prima_della_data"] = giornate_json(u.passate);
        Json dv = Json::array();
        for (const DaVedere& x : u.da_vedere)
            dv.push_back({{"cosa", x.cosa}, {"elemento", x.elemento}, {"corsa", x.corsa}, {"corsa_nuova", x.corsa_nuova.empty() ? Json(nullptr) : Json(x.corsa_nuova)},
                          {"dove", x.dove.empty() ? Json(nullptr) : Json(x.dove)}, {"messaggio", x.messaggio}});
        std::vector<Json> orari;
        for (std::size_t k = 0; k < u.orari.size(); ++k) orari.push_back(attorno::json(u.orari[k], u.seguono.voci[k], scritto));
        j["turni_che_seguono"] = seguono::voci_json(u.seguono, orari);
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
        ristampa::nel_json(j, u.ristampa, vista);
        j["avvisi"] = av;
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t;
    t += ritorni::allarmi_testo(u.da_fare);
    t += ristampa::tornano_testo(u.ristampa);
    if (!scritto) t += "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    t += u.titolo + "\n";
    if (!u.cosa.empty()) t += "Cosa cambia: " + cosa_testo(u.cosa) + ".\n";
    for (const VersioneToccata& x : u.versioni) {
        t += "  " + x.corsa + " versione " + std::to_string(x.numero) + ": " + x.stato + ", " + periodo(x.dopo ? *x.dopo : *x.prima);
        if (x.prima && x.dopo && (x.prima->from != x.dopo->from || x.prima->to != x.dopo->to)) t += " (prima " + periodo(*x.prima) + ")";
        t += "; corsa " + x.elemento + ".\n";
    }
    for (const DeviazioneToccata& x : u.deviazioni) {
        t += "  " + x.corsa + " deviazione " + std::to_string(x.numero) + " (versione " + std::to_string(x.versione) + "): " + x.stato + ", " + periodo_aperto(x.dopo ? *x.dopo : *x.prima);
        if (x.prima && x.dopo && (x.prima->dal != x.dopo->dal || x.prima->al != x.dopo->al)) t += " (prima " + periodo_aperto(*x.prima) + ")";
        t += "; corsa " + x.elemento + ".\n";
    }
    if (!u.deviazioni.empty() || !u.interruzioni.empty() || !u.date.empty()) t += "Giornate che cambiano: " + (u.cambiate.quante ? giornate_testo(u.cambiate) : std::string("nessuna")) + ".\n";
    if (u.tolte.quante)
        t += (cambia_o_correggi ? std::string("Giorni scoperti: la corsa girava e adesso no, ") : std::string("Non gira piu': ")) + giornate_testo(u.tolte) + ".\n";
    if (u.passate.quante)
        t += "Attenzione: cambiano anche giorni gia' passati alla data del comando (" + data(segno_data(par)) + "): " + giornate_testo(u.passate) + ".\n";
    if (!scritto && !u.lasciarli.empty())
        t += "Quei giorni tornano come se la corsa si fosse fatta. Per lasciarli annullati, al posto di questo comando: " + elenco_di(u.lasciarli, "; e ") + ".\n";
    t += ritorni::passate_testo(u.da_fare);
    for (const std::string& x : u.informazioni) t += x + "\n";
    std::vector<std::string> orari;
    for (std::size_t k = 0; k < u.orari.size(); ++k) orari.push_back(attorno::testo(u.orari[k], u.seguono.voci[k], scritto));
    t += seguono::voci_testo(u.seguono, orari);
    if (!u.da_vedere.empty()) {
        t += u.interruzioni.empty() ? "Da fare a mano (il programma non li cambia):\n" : "Nei turni (il programma non li cambia):\n";
        for (const DaVedere& x : u.da_vedere) t += "  - " + x.messaggio + ".\n";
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
    t += ristampa::in_fondo(u.ristampa, vista);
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
    if (c.nome == "nuova-deviazione") return Azione::DeviazioneNuova;
    if (c.nome == "correggi-deviazione") return Azione::DeviazioneCorretta;
    if (c.nome == "chiudi-deviazione") return p.riapri ? Azione::DeviazioneRiaperta : Azione::DeviazioneChiusa;
    if (c.nome == "togli-deviazione") return Azione::DeviazioneTolta;
    if (c.nome == "interrompi-corse") return Azione::InterruzioneScritta;
    if (c.nome == "correggi-interruzione") return Azione::InterruzioneCorretta;
    if (c.nome == "chiudi-interruzione") return p.riapri ? Azione::InterruzioneRiaperta : Azione::InterruzioneChiusa;
    if (c.nome == "togli-interruzione") return Azione::InterruzioneTolta;
    if (c.nome == "aggiungi-date-corsa") return Azione::DateAggiunte;
    if (c.nome == "togli-date-corsa") return Azione::DateTolte;
    return p.togli ? Azione::LottoTolto : Azione::Lotto;
}
bool con_ingresso(Azione a) {
    return a == Azione::NuovaLinea || a == Azione::NuovaCorsa || a == Azione::Cambia || a == Azione::CorreggiVersione || a == Azione::CorreggiCorsa ||
           a == Azione::CorreggiLinea || a == Azione::Lotto || a == Azione::DeviazioneNuova || a == Azione::DeviazioneCorretta || a == Azione::InterruzioneScritta ||
           a == Azione::InterruzioneCorretta || a == Azione::InterruzioneRiaperta || a == Azione::DateAggiunte;
}

}  // namespace

Risultato esegui_linea(const DefinizioneComando& comando, const Parametri& par) {
    const Azione azione = azione_di(comando, par);
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    if (par.versione < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "--versione e' un numero da 1 in su.");
    if (par.deviazione < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "--deviazione e' un numero da 1 in su.");
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    // I valori dopo la password, prima di aprire la cassaforte.
    std::vector<std::string> righe;
    if (azione == Azione::InterruzioneScritta || azione == Azione::InterruzioneCorretta || azione == Azione::InterruzioneRiaperta)
        righe = righe_dall_ingresso("Scrivi i valori, una riga per valore (es. \"motivo: Neve\", \"confermata da: mail del committente\", \"confermata il: 2027-02-01 17:40\", \"orario autista: "
                                    "dopo\"); una riga vuota per finire.\n");
    else if (con_ingresso(azione) || par.righe_dei_turni)
        righe = righe_dall_ingresso("Scrivi i valori, una riga per valore (es. \"nome: La linea delle 6.03\", \"fermata: 06:03 / F-STAZIONE\", \"orario: F-STAZIONE "
                                    "06:01\"); una riga vuota per finire.\n");
    const Visibilita mostrate = accesso::classi_chieste(par);   // quello che l'uscita mostra, anche nella voce del registro
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome, mostrate, std::string("anteprima delle linee (") + nome_azione(azione) + ")", accesso::ambiente());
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

LineaSu linea_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe, bool scritto) {
    const Calcolo c = calcola(azione_di(comando, par), vecchia, par, righe);
    cassaforte::Riepilogo r;
    return {c.nuova, uscita(comando, par, c, scritto, r, 0, {})};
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
    // Le giornate vere (kzero::LineDays, dopo i cambi temporanei): quelle in cui la corsa gira e quelle in cui un'interruzione la ferma, nel periodo del
    // pacchetto, per ogni versione (deviazione 0: tutte le sue) e per ogni deviazione.
    struct Conti {
        int gira = 0, interrotte = 0;
    };
    std::map<std::tuple<Code, int, int>, Conti> conti;
    for (const LineTrip& t : r.trips) {
        const std::optional<DateRange> tutto = kzero::line_trip_range(t);
        if (!tutto) continue;
        const kzero::LineDays giorni(t, idx);
        for (Day d = std::max(tutto->from, pk.from); d <= std::min(tutto->to, pk.to); ++d) {
            const kzero::LineDay x = giorni.on(d);
            if (!x.would_run()) continue;
            for (const int n : {0, x.deviation ? x.deviation->number : 0}) {
                Conti& y = conti[{t.code, x.version->number, n}];
                ++(x.runs() ? y.gira : y.interrotte);
                if (!x.deviation) break;
            }
        }
    }
    const auto conto = [&](const Code& corsa, int versione, int deviazione = 0) {
        const auto i = conti.find({corsa, versione, deviazione});
        return i == conti.end() ? Conti{} : i->second;
    };
    // Fin dove vale adesso quello che non ha la fine: la fine della versione; per un'interruzione, dell'ultima versione della corsa (vuoto: nessuna).
    const auto fine_corsa = [](const LineTrip& t, Day dal) -> std::optional<Day> {
        const std::optional<DateRange> x = kzero::line_trip_range(t);
        return x && x->to >= dal ? std::optional<Day>(x->to) : std::nullopt;
    };
    // Le giornate del periodo del pacchetto che un'interruzione ferma.
    const auto fermate_da = [&](const LineTrip& t, const kzero::LineInterruption& i) {
        const kzero::LineDays giorni(t, idx);
        const std::optional<DateRange> x = kzero::line_trip_range(t);
        int n = 0;
        for (Day d = x ? std::max({i.from, pk.from, x->from}) : 1; x && d <= std::min({i.to.value_or(pk.to), pk.to, x->to}); ++d) n += giorni.on(d).would_run() ? 1 : 0;
        return n;
    };
    // Una data aggiunta: con quale contenuto gira ("deviazione", "versione"), o perche' non serve ("gira_gia", "senza_versione").
    struct ComeGira {
        const char* come = "senza_versione";
        int versione = 0, deviazione = 0;
    };
    const auto come_gira = [&](const LineTrip& t, Day d) {
        const kzero::LineDay x = kzero::LineDays(t, idx).on(d);
        ComeGira c;
        if (!x.version) return c;
        c.versione = x.version->number;
        c.deviazione = x.deviation ? x.deviation->number : 0;
        c.come = x.planned ? "gira_gia" : x.deviation ? "deviazione" : "versione";
        return c;
    };
    // Lo stato di una linea, senza la data di oggi (il programma non usa l'orologio): senza corse, o se gira nel periodo del pacchetto.
    const auto stato = [&](const ServiceLine& l) -> std::string {
        if (!ha_versioni(r, l.code)) return "senza_corse";
        for (const LineTrip& t : r.trips)
            for (const LineTripVersion& v : t.versions)
                if (v.does(l.code) && conto(t.code, v.number).gira > 0) return "gira";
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
        const auto giorni_json = [](const kzero::Weekdays& w) {
            Json g = Json::array();
            for (int i = 0; i < 7; ++i)
                if (w.has(static_cast<kzero::Weekday>(i))) g.push_back(kGiorni[i]);
            return g;
        };
        const auto capolinea = [](const kzero::LineStop& s, kzero::Minutes ora) { return Json{{"luogo", s.place}, {"ora", ora_testo(ora)}}; };
        Json sj = Json::array();
        for (const ServiceLine* l : linee) {
            Json cj = Json::array(), ij = Json::array(), dj = Json::array();
            std::set<Code> sue;
            for (const Riga& x : corse(*l)) {
                const Json g = giorni_json(x.v->days);
                Json deviazioni = Json::array();
                for (const LineDeviation* d : kzero::line_deviations_of(*x.t, x.v->number)) {
                    const LineTripVersion y = kzero::line_deviation_as_version(*x.v, *d);
                    const Conti n = conto(x.t->code, x.v->number, d->number);
                    const auto q = std::find_if(d->lines.begin(), d->lines.end(), [&](const kzero::LinePart& z) { return z.line.code == l->code; });
                    deviazioni.push_back({{"numero", d->number}, {"dal", data(d->from)}, {"al", d->to ? Json(data(*d->to)) : Json(nullptr)}, {"aperta", !d->to}, {"vale_fino_al", data(y.valid.to)},
                                          {"giorni", d->days ? giorni_json(*d->days) : Json(nullptr)}, {"motivo", d->reason}, {"giornate_nel_periodo", n.gira}, {"giornate_interrotte", n.interrotte},
                                          {"da", q == d->lines.end() ? Json(nullptr) : punto(q->from)}, {"a", q == d->lines.end() ? Json(nullptr) : punto(q->to)},
                                          {"partenza", capolinea(d->stops.front(), d->stops.front().leaves())}, {"arrivo", capolinea(d->stops.back(), d->stops.back().time)},
                                          {"km_pieni", km_json(kzero::line_loaded_km(y))}, {"km_vuoti", km_json(kzero::line_empty_km(y))}, {"elemento", d->trip}});
                }
                if (sue.insert(x.t->code).second) {
                    for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(*x.t)) {
                        const std::optional<Day> fine = i->to ? i->to : fine_corsa(*x.t, i->from);
                        ij.push_back({{"corsa", x.t->code}, {"dal", data(i->from)}, {"al", i->to ? Json(data(*i->to)) : Json(nullptr)}, {"aperta", !i->to},
                                      {"vale_fino_al", fine ? Json(data(*fine)) : Json(nullptr)}, {"decisa_da", chi_codice(i->by)}, {"motivo", i->reason},
                                      {"giornate_nel_periodo", fermate_da(*x.t, *i)}});
                        // K-048: solo quello che c'e'.
                        if (i->confirmation) ij.back()["conferma"] = {{"da", i->confirmation->from}, {"data", data(i->confirmation->date)}, {"ora", ora_testo(i->confirmation->time)}};
                        JsonDati scelte = JsonDati::object();
                        linee::con_scelte(scelte, i->choices);
                        for (const auto& [k, v] : scelte.items()) ij.back()[k] = v.get<std::string>();
                        if (i->to_reorganize) ij.back()["da_riorganizzare"] = {{"data", data(i->to_reorganize->date)}, {"riferimento", i->to_reorganize->reference}};
                    }
                    for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(*x.t)) {
                        const ComeGira c = come_gira(*x.t, e->date);
                        dj.push_back({{"corsa", x.t->code}, {"data", data(e->date)}, {"motivo", e->reason}, {"come", c.come}, {"versione", c.versione ? Json(c.versione) : Json(nullptr)},
                                      {"deviazione", c.deviazione ? Json(c.deviazione) : Json(nullptr)}});
                    }
                }
                Json altre = Json::array();
                for (const kzero::LinePart& q : x.v->lines)
                    if (q.line.code != l->code) altre.push_back(q.line.code);
                cj.push_back({{"corsa", x.t->code}, {"nome", x.t->name}, {"versione", x.v->number}, {"dal", data(x.v->valid.from)}, {"al", data(x.v->valid.to)},
                              {"giorni", g}, {"calendario_base", x.v->base}, {"giornate_nel_periodo", conto(x.t->code, x.v->number).gira},
                              {"giornate_interrotte", conto(x.t->code, x.v->number).interrotte},
                              {"da", punto(x.pezzo->from)}, {"a", punto(x.pezzo->to)}, {"altre_linee", altre},
                              {"partenza", capolinea(x.v->stops.front(), x.v->stops.front().leaves())},
                              {"arrivo", capolinea(x.v->stops.back(), x.v->stops.back().time)},
                              {"km_pieni", km_json(kzero::line_loaded_km(*x.v))}, {"km_vuoti", km_json(kzero::line_empty_km(*x.v))}, {"elemento", x.v->trip}, {"deviazioni", deviazioni}});
            }
            Json e = Json::array();
            for (const kzero::ExternalCode& q : l->external) e.push_back({{"sistema", q.system}, {"tipo", q.type}, {"codice", q.code}});
            sj.push_back({{"codice", l->code}, {"nome", l->name}, {"contratto", l->contract.code}, {"lotto", l->lot ? Json(l->lot->code) : Json(nullptr)}, {"codici_esterni", e},
                          {"stato", stato(*l)},
                          {"fine", l->end ? Json{{"dal", data(l->end->from)}, {"decisa_da", l->end->by == kzero::LineEndBy::Company ? "azienda" : "committente"},
                                                 {"riferimento", l->end->mark.mark.reference}}
                                          : Json(nullptr)},
                          {"corse", cj}, {"interruzioni", ij}, {"date_aggiunte", dj}});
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
        const auto giornate = [](int n) { return std::to_string(n) + (n == 1 ? " giornata" : " giornate"); };
        // Quello che riguarda la corsa intera, dopo la sua ultima versione.
        const auto della_corsa = [&](const LineTrip& c) {
            for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(c)) {
                const std::optional<Day> fine = fine_corsa(c, i->from);
                t += "    Interruzione " + (i->to ? periodo({i->from, *i->to})
                                                  : "dal " + data(i->from) + " APERTA, " + (fine ? "adesso vale fino al " + data(*fine) : std::string("adesso non ferma nessun giorno: la corsa non ha versioni"))) +
                     ", decisa " + chi_testo(i->by) + " (" + i->reason + "): " + giornate(fermate_da(c, *i)) + " nel periodo del pacchetto";
                // K-048: chi l'ha confermata, le scelte solo per lei, e l'allarme.
                t += i->confirmation ? "; confermata da: " + i->confirmation->from + ", il " + data(i->confirmation->date) + " alle " + ora_testo(i->confirmation->time)
                                     : std::string("; SENZA CONFERMA scritta: chi la fa si presenta comunque");
                JsonDati scelte = JsonDati::object();
                linee::con_scelte(scelte, i->choices);
                for (const auto& [k, v] : scelte.items()) t += "; " + cosa_testo({k}) + ": " + cosa_testo({v.get<std::string>()});
                t += ".\n";
                if (i->to_reorganize)
                    t += "    DA RIORGANIZZARE dal " + data(i->to_reorganize->date) + " (" + i->to_reorganize->reference + "): in quei giorni la corsa si deve fare, e nessuno la fa. Per rimetterla: kzero "
                         "togli-interruzione --corse " + c.code + " --dal " + data(i->from) + ".\n";
            }
            for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(c)) {
                const ComeGira x = come_gira(c, e->date);
                const std::string come = x.come;
                t += "    Data aggiunta " + data(e->date) + " (" + e->reason + "): " +
                     (come == "senza_versione" ? std::string("quel giorno la corsa non ha nessuna versione, non gira")
                      : come == "gira_gia"     ? std::string("la corsa quel giorno gira gia', non serve")
                      : x.deviazione           ? "fa la deviazione " + std::to_string(x.deviazione)
                                               : "fa il percorso della versione " + std::to_string(x.versione)) +
                     ".\n";
            }
        };
        const std::vector<Riga> righe = corse(l);
        for (std::size_t n = 0; n < righe.size(); ++n) {
            const Riga& x = righe[n];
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
            if (!x.t->deviations.empty() || !x.t->interruptions.empty() || !x.t->extra_days.empty()) {
                const Conti q = conto(x.t->code, x.v->number);
                t += "    Nel periodo del pacchetto gira " + giornate(q.gira) + (q.interrotte ? ", piu' " + std::to_string(q.interrotte) + (q.interrotte == 1 ? " interrotta" : " interrotte") : "") + ".\n";
            }
            for (const LineDeviation* d : kzero::line_deviations_of(*x.t, x.v->number)) {
                const LineTripVersion y = kzero::line_deviation_as_version(*x.v, *d);
                const Conti q = conto(x.t->code, x.v->number, d->number);
                t += "    Deviazione " + std::to_string(d->number) + ", " + (d->to ? periodo({d->from, *d->to}) : "dal " + data(d->from) + " APERTA, adesso vale fino al " + data(y.valid.to)) +
                     (d->to && *d->to > y.valid.to ? " (adesso fino al " + data(y.valid.to) + ", la fine della versione)" : std::string()) +
                     (d->days ? ", solo " + giorni_testo(*d->days) : std::string()) + " (" + d->reason + "): " + ora_testo(d->stops.front().leaves()) + " " + d->stops.front().place + " - " +
                     ora_testo(d->stops.back().time) + " " + d->stops.back().place + "; km pieni " + km_testo(kzero::line_loaded_km(y)) + ", km vuoti " + km_testo(kzero::line_empty_km(y)) + "; " +
                     giornate(q.gira) + (q.interrotte ? ", piu' " + std::to_string(q.interrotte) + (q.interrotte == 1 ? " interrotta" : " interrotte") : "") + "; corsa " + d->trip + ".\n";
            }
            if (n + 1 == righe.size() || righe[n + 1].t != x.t) della_corsa(*x.t);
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
