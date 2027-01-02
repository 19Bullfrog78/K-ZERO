// K-Zero - bersagli del fuzzing (vedi bersagli.hpp).
#include "bersagli.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unistd.h>

#include "api.hpp"
#include "cassaforte.hpp"
#include "cassaforte_formato.hpp"
#include "chiusura.hpp"
#include "classi.hpp"
#include "password.hpp"
#include "registro.hpp"
#include "comandi.hpp"
#include "controllo.hpp"
#include "errori.hpp"
#include "orari.hpp"
#include "formato_dati.hpp"
#include "lettore.hpp"
#include "parametri.hpp"
#include "riservatezza.hpp"
#include "schede.hpp"
#include "schede_scrittura.hpp"
#include "schemi_dati.hpp"
#include "ricerca.hpp"
#include "tempo.hpp"
#include "uscita.hpp"
#include "elenco.hpp"
#include "excel.hpp"
#include "campi_ingresso.hpp"
#include "posti.hpp"
#include "schede_ditta.hpp"
#include "schede_persona.hpp"
#include "legami_persona.hpp"
#include "linee.hpp"
#include "linee_scrittura.hpp"
#include "preavvisi_testi.hpp"
#include "punti.hpp"
#include "segni_corse.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_seguono.hpp"
#include "turni_scrittura.hpp"
#include "../xlsx_prove.hpp"

namespace kzero::fuzz {

using namespace kzero::api;

namespace {

// Un risultato incoerente e' un guasto come un errore di memoria: si ferma tutto, e libFuzzer salva il caso.
[[noreturn]] void guasto(const std::string& cosa) {
    std::fprintf(stderr, "GUASTO: %s\n", cosa.c_str());
    std::abort();
}

// Il pacchetto demo senza un file.
class DemoSenza : public Sorgente {
public:
    explicit DemoSenza(std::string file) : demo_("esempi/demo"), file_(std::move(file)) {}
    std::vector<Voce> voci() const override {
        std::vector<Voce> v = demo_.voci();
        v.erase(std::remove_if(v.begin(), v.end(), [this](const Voce& x) { return x.nome == file_; }), v.end());
        return v;
    }
    FileLetto leggi(const std::string& nome, std::uintmax_t massimo) const override { return demo_.leggi(nome, massimo); }

private:
    PacchettoIncorporato demo_;
    std::string file_;
};

// Lettura del demo senza un file, fatta una volta sola: a ogni prova si legge solo il file da provare.
const Lettura& base_senza(const std::string& file) {
    static std::map<std::string, Lettura> basi;
    auto it = basi.find(file);
    if (it == basi.end()) {
        Lettura l = leggi_pacchetto(DemoSenza(file));
        l.problemi.erase(std::remove_if(l.problemi.begin(), l.problemi.end(),
                                        [](const kzero::Problem& p) { return p.check == kzero::Check::MissingManifest; }),
                         l.problemi.end());
        it = basi.emplace(file, std::move(l)).first;
    }
    return it->second;
}

// Il JSON scritto dal programma deve essere sempre valido (anche con byte qualsiasi nei messaggi).
void json_valido(const std::string& testo, const std::string& dove) {
    if (!JsonDati::accept(testo)) guasto(dove + ": il programma ha scritto un JSON non valido");
}

}  // namespace

std::vector<std::string> file_del_formato() {
    std::vector<std::string> v;
    for (const FileDati& f : file_dati()) v.push_back(f.file);
    return v;
}

// K-049: le ore del turno prima di una correzione (turni.json, "ore_di_prima"). Si riscrivono uguali; il segno si calcola per ogni giorno di un mese, e dice solo quello che c'e' scritto.
static void prova_ore_di_prima(const Lettura& lettura) {
    bool ce_ne_sono = false;
    for (const kzero::Shift& s : lettura.pacchetto.shifts)
        for (const kzero::ShiftVersion& v : s.versions)
            for (const kzero::LineEdit& e : v.edits) ce_ne_sono = ce_ne_sono || !e.hours_before.empty();
    if (!ce_ne_sono) return;
    const std::string scritto = turni::documento(lettura.pacchetto).dump();
    Lettura riletta = base_senza("turni.json");
    leggi_file("turni.json", scritto, riletta);
    if (!riletta.usato("turni.json") || turni::documento(riletta.pacchetto).dump() != scritto) guasto("le ore di prima non si riscrivono uguali");
    kzero::Package p = riletta.pacchetto;
    for (kzero::LineTrip& t : p.line_register.trips)   // ogni corsa di linea corretta lo stesso giorno del seme: l'orario di prima e' un minuto dopo
        for (kzero::LineTripVersion& v : t.versions) {
            kzero::LineEdit e;
            e.mark.mark.date = *kzero::day_from_text("2026-10-01");
            e.previous_stops = v.stops;
            for (kzero::LineStop& f : e.previous_stops) ++f.time;
            v.edits.push_back(std::move(e));
        }
    const kzero::Planner piano(p);
    const kzero::TripSigns segni(p, piano.index());
    for (const kzero::Shift& s : p.shifts)
        for (kzero::Day d = p.manifest.period.from; d <= std::min(p.manifest.period.to, p.manifest.period.from + 45); ++d) {
            kzero::ShiftDay sd;
            if (!piano.what_it_does(s, d, sd)) continue;
            const kzero::CorrectedHours h = segni.corrected_hours(sd, 14);
            if ((h.start && (h.start->since > d || h.start->before == sd.usual_start)) || (h.end && (h.end->since > d || h.end->before == sd.usual_end))) guasto("un segno che non dice niente");
        }
}

void prova_file_del_pacchetto(const std::string& file, const std::uint8_t* dati, std::size_t n) {
    Lettura lettura = base_senza(file);
    const std::string testo(reinterpret_cast<const char*>(dati), n);
    leggi_file(file, testo, lettura);
    // Un file usato deve essere stato letto tutto: nessun byte zero (la libreria JSON lo prende per la fine del file).
    if (lettura.usato(file) && testo.find('\0') != std::string::npos) guasto(file + ": file con un byte zero usato lo stesso");
    // Di base, con i soli dati personali (la regola dei luoghi sensibili) e con tutti i dati.
    for (const Visibilita v : {Visibilita{}, Visibilita{true, false}, Visibilita{true, true}}) {
        const Resoconto r = controlla_lettura(lettura, v);
        if (r.errori + r.avvisi != static_cast<int>(r.problemi.size()) + r.errori_riservati + r.avvisi_riservati)
            guasto("problemi contati e problemi elencati non coincidono");
        Json elenco = Json::array();
        for (const ProblemaPresentato& p : r.problemi) {
            // Di base nessuna posizione mostrata entra in un dato personale o particolare.
            if (!p.posizione.file.empty() && !visibile(classe_della_posizione(p.posizione, r.lettura), v))
                guasto(p.codice + ": posizione mostrata dentro un dato riservato: " + p.posizione.file + " " + p.posizione.pointer);
            if (p.messaggio.empty()) guasto(p.codice + ": messaggio vuoto");
            elenco.push_back({{"codice", p.codice}, {"messaggio", p.messaggio}, {"file", p.posizione.file},
                              {"puntatore", p.posizione.pointer}});
        }
        json_valido(testo_json(elenco), "controllo di " + file);
    }
    if (file == "turni.json" && lettura.usato(file) && lettura.forma_valida()) prova_ore_di_prima(lettura);
    // K-011: il resoconto degli orari (kzero ore) di una settimana, con tutti i dati: si costruisce senza guasti e conta solo
    // giorni dentro la settimana chiesta.
    if (lettura.forma_valida()) {
        kzero::HoursRequest richiesta;
        richiesta.report = true;
        richiesta.from = lettura.pacchetto.manifest.period.from;
        richiesta.to = richiesta.from + 6;
        kzero::HoursReport orari;
        (void)controlla_lettura(lettura, Visibilita{true, true}, &richiesta, &orari);
        for (const kzero::PersonHours& ph : orari.persons)
            for (const kzero::DayHours& dh : ph.days)
                if (!dh.pd || dh.pd->day < richiesta.from || dh.pd->day > richiesta.to) guasto("orari: un giorno fuori dal periodo chiesto");
    }
}

void prova_parametri(const std::uint8_t* dati, std::size_t n) {
    std::vector<std::string> argomenti(1);
    for (std::size_t i = 0; i < n && argomenti.size() <= 64; ++i) {
        if (dati[i] == 0) argomenti.emplace_back();
        else argomenti.back() += static_cast<char>(dati[i]);
    }
    if (n == 0) argomenti.clear();
    (void)formato_richiesto(argomenti);
    for (const DefinizioneComando& c : comandi()) {
        try {
            const Parametri p = leggi_parametri(c, argomenti);
            if (p.formato != Formato::Testo && p.formato != Formato::Json) guasto("formato sconosciuto");
        } catch (const ErroreKZero& e) {
            if (e.definizione().uscita != CodiceUscita::ErroreParametri) guasto("errore dei parametri con un'uscita diversa da 2");
            json_valido(testo_errori({e}, Formato::Json), "errore dei parametri");
        }
    }
    // L'intera esecuzione, ma non dei comandi che leggono il disco o il pacchetto demo (lenti, gia' provati sopra).
    if (!argomenti.empty() && (argomenti[0] == "controlla" || argomenti[0] == "giornata" || argomenti[0] == "dimostrazione")) return;
    const Esito e = esegui(argomenti);
    if (e.codice < 0 || e.codice > 3) guasto("codice di uscita fuori da 0-3");
    if (e.uscita.empty() == e.errori.empty()) guasto("o il risultato o l'errore, mai tutti e due o nessuno");
    if (formato_richiesto(argomenti) == Formato::Json) json_valido(e.uscita.empty() ? e.errori : e.uscita, "esegui");
    std::ostringstream uscita, errori;
    if (consegna(e, uscita, errori) != e.codice) guasto("consegna cambia il codice di uscita");
}

void prova_date_e_orari(const std::uint8_t* dati, std::size_t n) {
    const std::string t(reinterpret_cast<const char*>(dati), n);
    if (const auto d = kzero::day_from_text(t)) {
        if (kzero::text_from_day(*d) != t) guasto("data che non torna uguale: " + t);
        int a = 0, m = 0, g = 0;
        kzero::ymd_from_day(*d, a, m, g);
        if (kzero::day_from_ymd(a, m, g) != *d) guasto("anno, mese e giorno che non tornano: " + t);
        (void)kzero::weekday_of(*d);
    }
    if (const auto m = kzero::minutes_from_text(t)) {
        if (*m < 0) guasto("orario negativo: " + t);
        if (kzero::minutes_from_text(kzero::text_from_minutes(*m)) != m) guasto("orario che non torna uguale: " + t);
    }
    // Stessa regola delle date nel programma e negli schemi (che controllano i file): una data scritta e' valida per
    // tutti e due o per nessuno.
    static const std::regex data_dello_schema = [] {
        const JsonDati* s = SchemiDati::incorporati().schema("assenze", 1);
        return std::regex(s->at("definitions").at("data").at("pattern").get<std::string>());
    }();
    static const std::regex orario_dello_schema = [] {
        const JsonDati* s = SchemiDati::incorporati().schema("assenze", 1);
        return std::regex(s->at("definitions").at("orario").at("pattern").get<std::string>());
    }();
    if (t.size() <= 16) {
        if (std::regex_match(t, data_dello_schema) != kzero::day_from_text(t).has_value())
            guasto("data valida per lo schema e non per il programma, o il contrario: " + t);
        if (std::regex_match(t, orario_dello_schema) && !kzero::minutes_from_text(t))
            guasto("orario valido per lo schema ma non per il programma: " + t);
    }
}

// --- Cassaforte (K-010) -------------------------------------------------------------------------------------------------

namespace {

const cripto::PoliticaKdf& politica_fuzz() {
    static const cripto::PoliticaKdf p{{1, 8}, {1, 64}, {1, 8}};
    return p;
}

const std::string kIdFuzz = "0123456789abcdef0123456789abcdef";
const char* const kUtenti[3] = {"TUTTI", "PERSONALI", "PARTICOLARI"};
const char* const kPassword[3] = {"password di prova del fuzzing uno", "password di prova del fuzzing due",
                                  "password di prova del fuzzing tre"};

cripto::Segreto normalizzata(const std::string& t) {
    password::Problema p = password::Problema::Nessuno;
    return password::normalizza(cripto::Segreto(reinterpret_cast<const unsigned char*>(t.data()), t.size()), p);
}

// La cassaforte preparata una volta: tre utenti (tutti i permessi, i soli personali, i soli particolari) e un cambio delle
// chiavi (un quarto utente tolto), cosi' ci sono buste e storie. Dal K-011 aggiunta 2 i dati sono quelli del pacchetto di
// prova degli orari (il demo con in piu' la forzatura e la dichiarazione dell'azienda, con motivo e chi tra i legati); dal
// K-012 quelli del pacchetto di prova dei servizi, che lo comprende alle versioni nuove con i committenti privati (il nome di
// chi noleggia per andare al centro diurno tra i legati): i semi coprono ogni sezione e ogni file nuovo o cambiato.
struct Preparata {
    std::string file;
    std::string registro;
    std::string sezione_personali, sezione_particolari, sezione_legati, testo_registro;
    std::map<std::string, JsonDati> normali;   // i file normali del pacchetto
};

const Preparata& preparata() {
    static const Preparata p = [] {
        Preparata x;
        const Lettura l = leggi_pacchetto(CartellaSuDisco(std::string(KZERO_SORGENTI) + "/tests/esempi/k012-servizi"));
        chiusura::Separazione s = chiusura::separa(l);
        x.normali = s.normali;
        x.sezione_personali = cassaforte::formato::testo_sezione(s.contenuto.personali);
        x.sezione_particolari = cassaforte::formato::testo_sezione(s.contenuto.particolari);
        x.sezione_legati = cassaforte::formato::testo_sezione(s.contenuto.legati);
        cassaforte::Cassaforte c = cassaforte::Cassaforte::crea(kIdFuzz, "2099-12-31", kUtenti[0], normalizzata(kPassword[0]),
                                                                politica_fuzz(), std::move(s.contenuto));
        c.aggiungi_utente(kUtenti[1], cassaforte::Permessi{true, false}, normalizzata(kPassword[1]), politica_fuzz());
        c.aggiungi_utente(kUtenti[2], cassaforte::Permessi{false, true}, normalizzata(kPassword[2]), politica_fuzz());
        c.aggiungi_utente("VIA", cassaforte::Permessi{true, true}, normalizzata("un utente da togliere subito"), politica_fuzz());
        c.togli_utente("VIA");
        registro::Registro r = registro::nuovo(kIdFuzz);
        for (const char* comando : {"chiudi", "aggiungi-utente", "controlla"}) {
            registro::Voce v;
            v.ora = "2026-10-20T10:00:00Z";
            v.utente = kUtenti[0];
            v.comando = comando;
            v.aperte = {"personali", "particolari"};
            registro::aggiungi(r, v);
        }
        c.lega_registro(2, registro::impronta(r.voci[1]));
        x.file = c.file();
        x.registro = registro::scrivi(r, c);
        JsonDati voci = JsonDati::array();
        for (const registro::Voce& v : r.voci) voci.push_back(v.in_json());
        x.testo_registro = voci.dump();
        return x;
    }();
    return p;
}

const cassaforte::Cassaforte& aperta() {
    static const cassaforte::Cassaforte c =
        cassaforte::Cassaforte::apri(preparata().file, kIdFuzz, kUtenti[0], normalizzata(kPassword[0]), politica_fuzz());
    return c;
}

}  // namespace

void prova_cassaforte(const std::uint8_t* dati, std::size_t n) {
    const std::string_view file(reinterpret_cast<const char*>(dati), n);
    try {
        (void)cassaforte::leggi_intestazione(file);
    } catch (const cassaforte::ErroreCassaforte&) {
    }
    for (int u = 0; u < 3; ++u) {
        try {
            const cassaforte::Cassaforte c = cassaforte::Cassaforte::apri(file, kIdFuzz, kUtenti[u], normalizzata(kPassword[u]),
                                                                          politica_fuzz());
            // Aperta: deve essere coerente con i permessi dell'utente e riscriversi in un file che si riapre.
            const cassaforte::Permessi p = c.permessi();
            if ((!p.personali && !c.voci(Classe::Personale).empty()) || (!p.particolari && !c.voci(Classe::Particolare).empty()) ||
                (!p.tutti() && !c.voci_legate().empty()))
                guasto("cassaforte: voci decifrate senza il permesso");
            const std::string di_nuovo = c.file();
            (void)cassaforte::Cassaforte::apri(di_nuovo, kIdFuzz, kUtenti[u], normalizzata(kPassword[u]), politica_fuzz());
        } catch (const cassaforte::ErroreCassaforte&) {
        }
    }
}

void prova_cassaforte_voci(const std::uint8_t* dati, std::size_t n) {
    const std::string_view testo(reinterpret_cast<const char*>(dati), n);
    std::vector<Voce> voci;
    for (const Classe classe : {Classe::Personale, Classe::Particolare}) {
        if (!cassaforte::formato::voci_di(testo, classe, voci)) continue;
        std::map<std::string, std::vector<const Voce*>> per_file;
        for (const Voce& v : voci) per_file[v.file].push_back(&v);
        for (const auto& [file, x] : per_file) {
            const auto it = preparata().normali.find(file);
            if (it == preparata().normali.end()) continue;
            JsonDati d = it->second;
            std::vector<kzero::Problem> problemi;
            const bool unito = unisci(file, d, x, problemi);
            if (!unito && problemi.empty()) guasto("unione fallita senza problemi");
            if (!unito && d != it->second) guasto("unione fallita che ha cambiato il documento");
            if (unito) json_valido(d.dump(-1, ' ', false, JsonDati::error_handler_t::replace), "unione");
        }
    }
}

void prova_registro(const std::uint8_t* dati, std::size_t n) {
    try {
        (void)registro::leggi(std::string_view(reinterpret_cast<const char*>(dati), n), aperta());
    } catch (const registro::ErroreRegistro&) {
    }
}

void prova_registro_voci(const std::uint8_t* dati, std::size_t n) {
    cripto::Bytes id;
    cripto::da_esadecimale(kIdFuzz, id);
    try {
        const registro::Registro r = registro::voci_dal_testo(std::string_view(reinterpret_cast<const char*>(dati), n), id, 0, {});
        // Letto: riscritto come voci e riletto da' lo stesso.
        JsonDati voci = JsonDati::array();
        for (const registro::Voce& v : r.voci) voci.push_back(v.in_json());
        const std::string t = voci.dump(-1, ' ', false, JsonDati::error_handler_t::replace);
        if (registro::voci_dal_testo(t, id, 0, {}).voci.size() != r.voci.size()) guasto("registro riletto diverso");
    } catch (const registro::ErroreRegistro&) {
    }
}

void prova_password(const std::uint8_t* dati, std::size_t n) {
    const cripto::Segreto scritta(dati, n);
    password::Problema p1 = password::Problema::Nessuno, p2 = password::Problema::Nessuno;
    const cripto::Segreto a = password::normalizza(scritta, p1);
    std::size_t caratteri = 0;
    const cripto::Segreto b = password::nuova(scritta, {"UTENTE", "PACCHETTO"}, p2, caratteri);
    if (p2 == password::Problema::Nessuno) {
        if (p1 != password::Problema::Nessuno) guasto("password nuova accettata ma non valida per aprire");
        if (caratteri < password::kMinimoCaratteri || caratteri > password::kMassimoCaratteri) guasto("password fuori misura accettata");
        if (a.dimensione() != b.dimensione() || !cripto::uguali(a.dati(), b.dati(), a.dimensione()))
            guasto("password normalizzata in due modi diversi");
    }
    (void)password::spiegazione(p2, caratteri);
}

void scrivi_semi_cassaforte(const std::string& cartella) {
    namespace fs = std::filesystem;
    const Preparata& p = preparata();
    const auto scrivi = [&](const std::string& bersaglio, const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / bersaglio);
        std::ofstream(fs::path(cartella) / bersaglio / nome, std::ios::binary) << testo;
    };
    scrivi("cassaforte", "seme-demo", p.file);
    scrivi("cassaforte-voci", "seme-personali", p.sezione_personali);
    scrivi("cassaforte-voci", "seme-particolari", p.sezione_particolari);
    scrivi("cassaforte-voci", "seme-legati", p.sezione_legati);
    scrivi("registro", "seme-demo", p.registro);
    scrivi("registro-voci", "seme-demo", p.testo_registro);
    scrivi("password", "seme-frase", "una frase lunga come password");
    scrivi("password", "seme-accenti", "un caff\xC3\xA8 lungo per tutti");
    scrivi("password", "seme-corta", "corta");
}

int prova_semi_cassaforte() {
    const Preparata& p = preparata();
    const auto u = [](const std::string& t) { return reinterpret_cast<const std::uint8_t*>(t.data()); };
    prova_cassaforte(u(p.file), p.file.size());
    prova_cassaforte_voci(u(p.sezione_personali), p.sezione_personali.size());
    prova_cassaforte_voci(u(p.sezione_particolari), p.sezione_particolari.size());
    prova_cassaforte_voci(u(p.sezione_legati), p.sezione_legati.size());
    prova_registro(u(p.registro), p.registro.size());
    prova_registro_voci(u(p.testo_registro), p.testo_registro.size());
    const std::string frase = "una frase lunga come password";
    prova_password(u(frase), frase.size());
    // I semi devono passare davvero: la cassaforte si apre per tutti e tre, il registro si legge.
    for (int k = 0; k < 3; ++k)
        (void)cassaforte::Cassaforte::apri(p.file, kIdFuzz, kUtenti[k], normalizzata(kPassword[k]), politica_fuzz());
    (void)registro::leggi(p.registro, aperta());
    return 8;
}

// --- Elenco utenti del committente (K-019) ----------------------------------------------------------------------------

namespace {

std::string testo_di(const std::string& file) {
    std::ifstream in(file, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

// Il pacchetto di prova dell'elenco: il demo con i profili e i codici esterni di tests/esempi/k019-elenco, letto una volta.
const Lettura& lettura_elenco() {
    static const Lettura l = [] {
        PacchettoInMemoria m;
        const PacchettoIncorporato demo("esempi/demo");
        const std::string k019 = std::string(KZERO_SORGENTI) + "/tests/esempi/k019-elenco/";
        const JsonDati codici = JsonDati::parse(testo_di(k019 + "codici_esterni.json"));
        for (const auto& v : demo.voci()) {
            std::string t = demo.leggi(v.nome, kMassimoByteFile).testo;
            for (const char* f : {"scuole", "luoghi"})
                if (v.nome == std::string(f) + ".json") {
                    JsonDati d = JsonDati::parse(t);
                    for (JsonDati& x : d.at(f)) {
                        const std::string c = x.at("codice").get<std::string>();
                        if (!codici.at(f).contains(c)) continue;
                        if (!x.contains("codici_esterni")) x["codici_esterni"] = JsonDati::array();
                        for (const JsonDati& e : codici.at(f).at(c)) x["codici_esterni"].push_back(e);
                    }
                    t = d.dump();
                }
            m.file[v.nome] = t;
        }
        m.file["profili_elenchi.json"] = testo_di(k019 + "profili_elenchi.json");
        Lettura x = leggi_pacchetto(m);
        if (!x.forma_valida()) guasto("pacchetto di prova dell'elenco con errori di forma");
        return x;
    }();
    return l;
}

kzero::Table tabella_da_testo(const std::string& t) {
    kzero::Table out;
    std::size_t a = 0;
    int numero = 0;
    while (a <= t.size() && numero < 2000) {
        std::size_t b = t.find('\n', a);
        if (b == std::string::npos) b = t.size();
        const std::string riga = t.substr(a, b - a);
        kzero::TableRow r;
        r.number = ++numero;
        std::size_t c = 0;
        int colonna = 0;
        for (;;) {
            const std::size_t d = std::min(riga.find('\t', c), riga.size());
            std::string cella = riga.substr(c, d - c);
            if (!cella.empty() && cella[0] == '#') cella.erase(0, 1);   // come nei testi delle prove: "#3" e' il numero 3
            ++colonna;
            if (!cella.empty()) r.cells.push_back({colonna, cella, cella == "!"});
            if (d >= riga.size()) break;
            c = d + 1;
        }
        if (!r.cells.empty()) out.rows.push_back(std::move(r));
        if (b == t.size()) break;
        a = b + 1;
    }
    return out;
}

}  // namespace

void prova_elenco_archivio(const std::uint8_t* dati, std::size_t n) {
    const std::string_view f(reinterpret_cast<const char*>(dati), n);
    try {
        const excel::Foglio s = excel::leggi_foglio(f, "");
        for (const excel::Riga& r : s.righe) {
            if (r.numero == 0 || r.numero > excel::limiti().righe) guasto("riga fuori dai limiti");
            for (const excel::Cella& c : r.celle)
                if (c.colonna == 0 || c.colonna > excel::limiti().colonne || c.testo.size() > excel::limiti().cella)
                    guasto("cella fuori dai limiti");
        }
    } catch (const excel::ErroreExcel&) {
    }
    try {
        (void)excel::nomi_delle_parti(f);
    } catch (const excel::ErroreExcel&) {
    }
}

void prova_elenco_foglio(const std::uint8_t* dati, std::size_t n) {
    const std::string_view x(reinterpret_cast<const char*>(dati), n);
    try {
        (void)excel::testi_condivisi_da_xml(x);
    } catch (const excel::ErroreExcel&) {
    }
    try {
        const excel::Foglio s = excel::foglio_da_xml(x, {"uno", "due", "tre"});
        for (std::size_t i = 1; i < s.righe.size(); ++i)
            if (s.righe[i].numero <= s.righe[i - 1].numero) guasto("righe fuori ordine");
        if (!s.unioni.empty()) guasto("caselle unite lette senza chiederle");
    } catch (const excel::ErroreExcel&) {
    }
    // K-031: le caselle unite (solo le schede persona). Zone in ordine di prima casella, mai sovrapposte, dentro i limiti; ogni casella di
    // una zona si vede con il valore della prima (o senza valore); le stesse celle di senza le unioni.
    try {
        const excel::Foglio s = excel::foglio_da_xml(x, {"uno", "due", "tre"}, excel::limiti(), true);
        const excel::Limiti& li = excel::limiti();
        for (std::size_t i = 0; i < s.unioni.size(); ++i) {
            const excel::Unione& u = s.unioni[i];
            if (u.riga1 < 1 || u.colonna1 < 1 || u.riga2 < u.riga1 || u.colonna2 < u.colonna1 || u.riga2 > li.righe || u.colonna2 > li.colonne)
                guasto("zona di caselle unite rovesciata o fuori dai limiti");
            if (i && std::make_pair(u.riga1, u.colonna1) <= std::make_pair(s.unioni[i - 1].riga1, s.unioni[i - 1].colonna1))
                guasto("zone di caselle unite fuori ordine");
            for (std::size_t j = 0; j < i; ++j) {
                const excel::Unione& v = s.unioni[j];
                if (u.riga1 <= v.riga2 && v.riga1 <= u.riga2 && u.colonna1 <= v.colonna2 && v.colonna1 <= u.colonna2)
                    guasto("zone di caselle unite sovrapposte");
            }
            const excel::Cella* prima = excel::cella_vista(s, u.riga1, u.colonna1);
            for (std::uint32_t r = u.riga1; r <= u.riga2 && r < u.riga1 + 4; ++r)
                for (std::uint32_t c = u.colonna1; c <= u.colonna2 && c < u.colonna1 + 4; ++c)
                    if (excel::cella_vista(s, r, c) != prima) guasto("casella di una zona unita con un valore diverso dalla prima");
        }
        const excel::Foglio senza = excel::foglio_da_xml(x, {"uno", "due", "tre"});
        if (senza.righe.size() != s.righe.size()) guasto("le caselle unite cambiano le righe lette");
    } catch (const excel::ErroreExcel&) {
    }
}

void prova_elenco_righe(const std::uint8_t* dati, std::size_t n) {
    const Lettura& l = lettura_elenco();
    const kzero::Index idx(l.pacchetto);
    const std::string t(reinterpret_cast<const char*>(dati), n);
    const kzero::Table tabella = tabella_da_testo(t);
    for (const kzero::ReadingProfile& p : l.pacchetto.reading_profiles) {
        // Le celle una per una, con ogni forma del profilo.
        for (const kzero::TableRow& r : tabella.rows)
            for (const kzero::TableCell& c : r.cells) {
                (void)kzero::parse_routes(c.text, p);
                (void)kzero::parse_status(c.text, p);
                for (const kzero::ProfileTimes& o : p.times) {
                    const kzero::TimesParse x = kzero::parse_times(c.text, o, p, 2026);
                    if (x.fault && !x.times.empty()) guasto("orari letti a meta'");
                    for (const kzero::ListUserTime& v : x.times)
                        if (v.dates.to < v.dates.from || v.time < 0 || v.time >= 24 * 60) guasto("orario incoerente");
                }
            }
        // Le righe e il confronto: righe lette + illeggibili = righe dei dati; codici nuovi in ordine e unici.
        const kzero::ListRead letto = kzero::read_list(tabella, p, idx, 2026, nullptr);
        if (letto.fault != kzero::TableFault::None) continue;
        std::set<int> righe;
        for (const kzero::ParsedUser& u : letto.users) righe.insert(u.row);
        for (int r : letto.unreadable_rows)
            if (righe.count(r)) guasto("riga sia letta sia illeggibile");
        for (const bool completo : {true, false}) {
            const kzero::ListMerge m = kzero::merge_list(l.pacchetto, p, 2026, letto, completo, std::string(64, '0'));
            std::set<std::string> codici;
            for (const kzero::ListUser& u : m.list.users)
                if (!codici.insert(u.code).second) guasto("codice ripetuto nell'elenco");
            if (m.list.users.size() != letto.users.size()) guasto("utenti persi o inventati");
        }
    }
}

void prova_elenco_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    if (r.righe.size() > campi::kRighe) guasto("troppe righe accettate");
    for (const std::string& x : r.righe)
        if (x.size() > campi::kRigaByte || x.find('\n') != std::string::npos || x.empty()) guasto("riga fuori dai limiti accettata");
    const Lettura& l = lettura_elenco();
    const kzero::Index idx(l.pacchetto);
    for (const kzero::ReadingProfile& p : l.pacchetto.reading_profiles) {
        // Un elenco con un utente (casa a Pradello), su cui provare l'aggiunta e il cambio.
        kzero::ClientList lista;
        lista.client = kzero::Ref{p.client.code, {}};
        lista.profile = kzero::Ref{p.code, {}};
        lista.first_year = 2026;
        kzero::ListUser u;
        u.code = "U-000001";
        u.name = "PROVA UNO";
        u.school = kzero::Ref{l.pacchetto.schools.front().code, {}};
        u.home = kzero::ListUserHome{"Pradello", "", "via Roma", "3"};
        lista.users.push_back(u);
        for (const bool aggiungere : {true, false}) {
            const kzero::ManualParse in = kzero::parse_manual(r.righe, p, idx, 2026, aggiungere ? nullptr : &u, aggiungere);
            if (in.error.fault != kzero::ManualFault::None) {
                if (!in.fields.empty()) guasto("campi letti a meta' con un errore");
                continue;
            }
            for (const kzero::ListUserTime& t : in.values.times)
                if (t.dates.to < t.dates.from || t.time < 0 || t.time >= 24 * 60 || t.column.empty()) guasto("orario incoerente");
            if (in.values.class_number && (*in.values.class_number < 0 || *in.values.class_number > 20)) guasto("classe fuori dai limiti");
            kzero::ClientList x = lista;
            const kzero::ManualMark segno{"prova", kzero::day_from_ymd(2026, 11, 12)};
            const kzero::ManualOutcome o =
                aggiungere ? kzero::manual_add(l.pacchetto, x, in, segno) : kzero::manual_change(x, "U-000001", in, segno);
            if (o.refusal != kzero::ManualRefusal::None) {
                if (x.users.size() != lista.users.size()) guasto("elenco cambiato con un rifiuto");
                continue;
            }
            std::set<std::string> codici;
            for (const kzero::ListUser& y : x.users)
                if (!codici.insert(y.code).second) guasto("codice ripetuto dopo una modifica a mano");
        }
    }
}

// K-031: le righe e le zone unite del foglio delle schede persona di prova (tests/esempi/k031-persone), come le legge tests/xlsx_prove.hpp.
std::vector<std::vector<std::string>> righe_tsv_k031() {
    std::vector<std::vector<std::string>> out;
    std::istringstream in(testo_di(std::string(KZERO_SORGENTI) + "/tests/esempi/k031-persone/schede.tsv"));
    for (std::string r; std::getline(in, r);) {
        std::vector<std::string> x;
        std::size_t a = 0;
        for (;;) {
            const std::size_t b = std::min(r.find('\t', a), r.size());
            x.push_back(r.substr(a, b - a));
            if (b >= r.size()) break;
            a = b + 1;
        }
        out.push_back(x);
    }
    return out;
}
std::vector<std::string> unioni_k031() {
    std::vector<std::string> out;
    std::istringstream in(testo_di(std::string(KZERO_SORGENTI) + "/tests/esempi/k031-persone/unioni.txt"));
    for (std::string r; std::getline(in, r);)
        if (!r.empty()) out.push_back(r);
    return out;
}

void scrivi_semi_elenco(const std::string& cartella) {
    namespace fs = std::filesystem;
    const std::string k019 = std::string(KZERO_SORGENTI) + "/tests/esempi/k019-elenco/";
    const auto scrivi = [&](const std::string& bersaglio, const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / bersaglio);
        std::ofstream(fs::path(cartella) / bersaglio / nome, std::ios::binary) << testo;
    };
    // K-020: campi di una modifica a mano, buoni (gli stessi testi del file) e uno con i limiti.
    scrivi("elenco-campi", "seme-aggiunta",
           "nome: ROSA DEMO\nscuola: Scuola primaria Valfonda\nstato: SOSPESO - nota\npercorsi: AM/ALFA RM/DITTA GAMMA RP/LINEA C SCOL.\n"
           "comune: Pradello\nfrazione:\nvia: via dei Mille\ncivico: 7\nclasse: 3\nsezione: A\nfermata: PRADELLO PIAZZA\n"
           "orari ORARI MATTINA: AM: 08:00 LU-MA-ME-GI-VE | RM: 12:00 LU-MA-ME-GI-VE\n"
           "orari ORARI POMERIGGIO: //LU o 15.50 [15/09-09/06] //ME f1 15.50 [17/09-23/01] - f2 15.50 [28/01-05/06] //VE rm 12.00\n");
    scrivi("elenco-campi", "seme-cambio", "Via: via Nuova\nCOMUNE: Pradello\nfrazione: Croce\ncivico: 21/C\n\nnome: dopo la riga vuota\n");
    scrivi("elenco-campi", "seme-altro-profilo", "Cognome Nome: x\nnome: TPV PROVA\nscuola: IST. SUPERIORE VALFONDA\nstato: Regolare\n"
                                                "percorsi: ANDATA/ALFA\ncomune: Valfonda\nvia: via Alta\n");
    for (const char* nome : {"prima-lettura", "seconda-lettura"}) {
        const std::string tsv = testo_di(k019 + nome + ".tsv");
        scrivi("elenco-righe", std::string("seme-") + nome, tsv);
        std::vector<std::vector<std::string>> righe;
        const kzero::Table t = tabella_da_testo(tsv);
        for (const kzero::TableRow& r : t.rows) {
            std::vector<std::string> x;
            for (const kzero::TableCell& c : r.cells) {
                if (x.size() < static_cast<std::size_t>(c.column - 1)) x.resize(static_cast<std::size_t>(c.column - 1));
                const bool numero = !c.text.empty() && std::all_of(c.text.begin(), c.text.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
                x.push_back(numero ? "#" + c.text : c.text);
            }
            righe.push_back(x);
        }
        for (int metodo : {0, 8}) {
            const std::vector<kzero::prove::xlsx::Parte> parti = kzero::prove::xlsx::parti_xlsx({kzero::prove::xlsx::Foglio{"Foglio1", righe, false, {}}}, metodo);
            scrivi("elenco-archivio", std::string("seme-") + nome + "-" + std::to_string(metodo),
                   kzero::prove::xlsx::Archivio{parti, 0}.scrivi());
            for (const kzero::prove::xlsx::Parte& p : parti)
                if (p.nome == "xl/worksheets/sheet1.xml" && metodo == 0) scrivi("elenco-foglio", std::string("seme-") + nome + "-foglio", p.dati);
                else if (p.nome == "xl/sharedStrings.xml" && metodo == 0) scrivi("elenco-foglio", std::string("seme-") + nome + "-testi", p.dati);
        }
    }
    // K-031: il foglio delle schede persona di prova, con le caselle unite (tests/esempi/k031-persone).
    const std::string k031 = std::string(KZERO_SORGENTI) + "/tests/esempi/k031-persone/";
    for (const kzero::prove::xlsx::Parte& p : kzero::prove::xlsx::parti_xlsx({kzero::prove::xlsx::Foglio{"Sheet1", righe_tsv_k031(), false, unioni_k031()}}, 0))
        if (p.nome == "xl/worksheets/sheet1.xml") scrivi("elenco-foglio", "seme-schede-persona-foglio", p.dati);
}

int prova_semi_elenco() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-elenco-" + std::to_string(::getpid()));
    scrivi_semi_elenco(cartella.string());
    int n = 0;
    for (const char* b : {"elenco-archivio", "elenco-foglio", "elenco-righe", "elenco-campi"})
        for (const auto& e : fs::directory_iterator(cartella / b)) {
            const std::string t = testo_di(e.path().string());
            prova(b, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
            ++n;
        }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // I semi devono essere buoni: i file si leggono e le righe sono tutte lette.
    const std::string tsv = testo_di(std::string(KZERO_SORGENTI) + "/tests/esempi/k019-elenco/prima-lettura.tsv");
    const kzero::ListRead l = kzero::read_list(tabella_da_testo(tsv), lettura_elenco().pacchetto.reading_profiles.at(0),
                                               kzero::Index(lettura_elenco().pacchetto), 2026, nullptr);
    if (l.users.size() != 5) guasto("il seme delle righe non si legge tutto");
    return n;
}

// --- Schede dei servizi (K-021) --------------------------------------------------------------------------------------------

namespace {

const Lettura& lettura_schede() {
    static const Lettura l = [] {
        PacchettoInMemoria m;
        const PacchettoIncorporato demo("esempi/demo");
        const std::string k019 = std::string(KZERO_SORGENTI) + "/tests/esempi/k019-elenco/";
        const std::string k021 = std::string(KZERO_SORGENTI) + "/tests/esempi/k021-schede/";
        const std::string k023 = std::string(KZERO_SORGENTI) + "/tests/esempi/k023-schede/";
        const std::string k024 = std::string(KZERO_SORGENTI) + "/tests/esempi/k024-schede/";
        const JsonDati c19 = JsonDati::parse(testo_di(k019 + "codici_esterni.json"));
        const JsonDati c21 = JsonDati::parse(testo_di(k021 + "codici_esterni.json"));
        const JsonDati c23 = JsonDati::parse(testo_di(k023 + "codici_esterni.json"));
        const JsonDati c24 = JsonDati::parse(testo_di(k024 + "codici_esterni.json"));
        for (const auto& v : demo.voci()) {
            std::string t = demo.leggi(v.nome, kMassimoByteFile).testo;
            for (const char* f : {"scuole", "luoghi", "calendari"})
                if (v.nome == std::string(f) + ".json") {
                    JsonDati d = JsonDati::parse(t);
                    for (JsonDati& x : d.at(f)) {
                        const std::string c = x.at("codice").get<std::string>();
                        for (const JsonDati* codici : {&c19, &c21, &c23, &c24}) {
                            if (!codici->contains(f) || !codici->at(f).contains(c)) continue;
                            if (!x.contains("codici_esterni")) x["codici_esterni"] = JsonDati::array();
                            for (const JsonDati& e : codici->at(f).at(c)) x["codici_esterni"].push_back(e);
                        }
                    }
                    t = d.dump();
                }
            m.file[v.nome] = t;
        }
        // K-023: i profili alla versione 2 (PS-CVA con il foglio delle interruzioni, PS-CVA-H per i servizi per disabili). K-024: alla
        // versione 3 (la contiene) e, in piu', il profilo del K-024 (regola del tipo sul calendario e colonna dei disabili) e uno con
        // regole su tutte e quattro le colonne, anche con tipi diversi sulla stessa scheda (si deve fermare).
        JsonDati pr = JsonDati::parse(testo_di(k023 + "profili_schede.json"));
        pr["schema_versione"] = 4;   // K-026: la 4 contiene le altre
        JsonDati p24 = JsonDati::parse(testo_di(k024 + "profili_schede.json")).at("profili").at(0);
        p24["codice"] = "PS-CVA-T";
        JsonDati p4 = p24;
        p4["codice"] = "PS-CVA-R";
        p4.at("colonne").at("schede").erase("disabili");
        const auto regola = [](const char* c, const char* col, std::vector<std::string> v, const char* tipo, const char* gruppo) {
            return JsonDati{{"codice", c}, {"colonna", col}, {"valori", v}, {"servizio", {{"tipo", tipo}, {"tipo_gruppo", gruppo}}}};
        };
        p4["regole_tipo"] = JsonDati::array({regola("RT-1", "calendario", {"SPECIALE-A", "FERIALE"}, "disabili", "disabili"),
                                            regola("RT-2", "servizio", {"Andata Mattino"}, "linea", "utenti_linea"),
                                            regola("RT-3", "scuole", {"Centro diurno Il Faro"}, "disabili", "disabili"),
                                            regola("RT-4", "cadenza", {"Ogni 15 giorni"}, "ncc", "adulti_autorizzati")});
        pr.at("profili").push_back(p24);
        pr.at("profili").push_back(p4);
        // K-026: un profilo alla versione 4 con la colonna del mezzo (il K-024 con "Mezzo" in fondo, come tests/esempi/k026-schede).
        JsonDati p26 = p24;
        p26["codice"] = "PS-CVA-M";
        p26.at("colonne").at("schede")["mezzo"] = "Mezzo";
        pr.at("profili").push_back(p26);
        m.file["profili_schede.json"] = pr.dump(2);
        // K-026: i mezzi del demo con un prestito di BETA-01 all'azienda ALFA del contratto CT-SCU per una parte dell'anno e una targa su due
        // mezzi (BETA-03 con la targa di ALFA-02), cosi' il riconoscimento passa da tutte le sue strade.
        JsonDati mz = JsonDati::parse(m.file.at("mezzi.json"));
        for (JsonDati& x : mz.at("mezzi"))
            if (x.at("codice") == "BETA-01")
                x["prestiti"] = JsonDati::array({{{"azienda", "ALFA"}, {"accordo", "prova"}, {"dal", "2026-09-21"}, {"al", "2027-01-31"}}});
        JsonDati doppio = mz.at("mezzi").at(0);
        doppio["codice"] = "BETA-03";
        doppio["azienda"] = "BETA";
        doppio["targa"] = "AA 102 AA";
        mz.at("mezzi").push_back(doppio);
        m.file["mezzi.json"] = mz.dump(2);
        Lettura x = leggi_pacchetto(m);
        if (!x.forma_valida()) guasto("pacchetto di prova delle schede con errori di forma");
        return x;
    }();
    return l;
}

// Le quattro tabelle dal testo: i fogli separati da una riga "@@" (schede, fermate, date e, dal K-023, interruzioni).
kzero::CardTables tabelle_da_testo(const std::string& t) {
    std::vector<std::string> parti(1);
    std::size_t a = 0;
    while (a <= t.size()) {
        const std::size_t b = std::min(t.find('\n', a), t.size());
        const std::string riga = t.substr(a, b - a);
        if (riga == "@@" && parti.size() < 4) parti.emplace_back();
        else parti.back() += riga + "\n";
        if (b == t.size()) break;
        a = b + 1;
    }
    parti.resize(4);
    return {tabella_da_testo(parti[0]), tabella_da_testo(parti[1]), tabella_da_testo(parti[2]), tabella_da_testo(parti[3])};
}

}  // namespace

void prova_schede_righe(const std::uint8_t* dati, std::size_t n) {
    const Lettura& l = lettura_schede();
    const kzero::Index idx(l.pacchetto);
    const kzero::CardTables tab = tabelle_da_testo(std::string(reinterpret_cast<const char*>(dati), n));
    // K-023: tutti i profili di prova (con il foglio delle interruzioni); K-024: con le regole del tipo e la colonna dei disabili.
    for (const kzero::CardProfile& p : l.pacchetto.card_profiles) {
        for (const bool date1904 : {false, true}) {
            const kzero::CardsRead r = kzero::read_cards(tab, p, idx, date1904);
            if (r.fault != kzero::TableFault::None) continue;
            // Una scheda letta torna sempre con i suoi totali: mai una scheda che non torna accettata.
            for (const kzero::CardRead& c : r.cards) {
                if (c.fault) continue;
                const kzero::Card& k = c.card;
                int su = 0, giu = 0, a_bordo = 0;
                double pieni = 0, vuoti = 0;
                if (k.stops.size() < 2 || k.schools.empty() || k.to < k.from || k.base_calendar.empty()) guasto("scheda incompleta accettata");
                for (std::size_t i = 0; i < k.stops.size(); ++i) {
                    const kzero::CardStop& s = k.stops[i];
                    if (i && s.time < k.stops[i - 1].time) guasto("orario all'indietro accettato");
                    a_bordo += s.boarding - s.alighting;
                    if (a_bordo < 0) guasto("piu' persone scese di quelle a bordo");
                    su += s.boarding;
                    giu += s.alighting;
                    pieni += s.loaded_km.value_or(0.0);
                    vuoti += s.empty_km.value_or(0.0);
                }
                if (su != k.pupils || giu != k.pupils) guasto("totali che non tornano accettati");
                if (std::llround(pieni * 100) != std::llround(k.total_loaded_km * 100) || std::llround(vuoti * 100) != std::llround(k.total_empty_km * 100))
                    guasto("km che non tornano accettati");
                if (k.cadence_form == kzero::CadenceForm::ListedDates && k.dates.empty()) guasto("date elencate vuote accettate");
                // K-023: interruzioni dentro il periodo, in ordine, senza sovrapposizioni, mai su una data elencata.
                for (std::size_t i = 0; i < k.breaks.size(); ++i) {
                    const kzero::DateRange& b = k.breaks[i];
                    if (b.to < b.from || b.from < k.from || b.to > k.to) guasto("interruzione rovesciata o fuori dal periodo accettata");
                    if (i && b.from <= k.breaks[i - 1].to) guasto("interruzioni sovrapposte o fuori ordine accettate");
                    for (kzero::Day d : k.dates)
                        if (d >= b.from && d <= b.to) guasto("data elencata dentro un'interruzione accettata");
                }
                // K-023: una scuola senza la sua riga solo nella coincidenza (una scuola sola, la corsa che finisce o comincia in un punto
                // di trasbordo autorizzato, con qualcuno che prosegue).
                const std::optional<kzero::CardTransferEnd> coincidenza = kzero::card_transfer_end(k, idx);
                for (const kzero::Code& sc : k.schools) {
                    const kzero::School* x = idx.school(sc);
                    const bool riga = x && std::any_of(k.stops.begin(), k.stops.end(), [&](const kzero::CardStop& f) {
                                          return f.match == kzero::CardStopMatch::School && f.place == x->place.code;
                                      });
                    if (!riga && !(coincidenza && coincidenza->school == sc && k.schools.size() == 1))
                        guasto("scuola senza la sua riga accettata fuori dalla coincidenza");
                }
                // K-024: il numero dei disabili mai piu' delle persone a bordo (accompagnatore escluso); il tipo sempre scelto (il profilo
                // lo conosce), e quello della regola che dice, o del profilo; mai due regole che scattano con tipi diversi (si ricostruisce
                // per calendario, cadenza e verso e momento, che la scheda letta ha come parola; le scuole sono codici).
                if (k.disabled && (*k.disabled < 0 || *k.disabled > kzero::card_passengers(k))) guasto("piu' disabili delle persone a bordo accettati");
                if (!k.chosen) guasto("scheda letta senza il tipo");
                const kzero::CardTypeRule* da = nullptr;
                for (const kzero::CardTypeRule& g : p.type_rules)
                    if (g.code == k.chosen->rule) da = &g;
                if (k.chosen->from_rule ? (!da || !da->kind || *da->kind != k.chosen->kind) : (!p.kind || *p.kind != k.chosen->kind))
                    guasto("tipo diverso da quello della regola o del profilo");
                for (const kzero::CardTypeRule& g : p.type_rules) {
                    std::string cella;
                    if (g.column == kzero::CardRuleColumn::Calendar) cella = k.calendar_word;
                    else if (g.column == kzero::CardRuleColumn::Cadence) cella = k.cadence_word;
                    else if (g.column == kzero::CardRuleColumn::Service) cella = k.service_text;
                    else continue;
                    const bool scatta = std::any_of(g.values.begin(), g.values.end(),
                                                    [&](const std::string& v) { return kzero::normalize_name(v) == kzero::normalize_name(cella); });
                    if (scatta && (!g.kind || *g.kind != k.chosen->kind)) guasto("due regole con tipi diversi accettate");
                    if (scatta && !k.chosen->from_rule) guasto("regola che scatta ignorata");
                }
                // K-026: il mezzo letto ha sempre lettere o cifre (una cella senza e' "non scritto") e non e' ancora riconosciuto (si
                // riconosce con il registro, che sa il contratto e il periodo).
                if (k.vehicle && (kzero::plate_key(k.vehicle->written).empty() || k.vehicle->code || !k.vehicle->additions.empty()))
                    guasto("mezzo letto senza targa o gia' riconosciuto");
                if (k.vehicle && p.card_cols.vehicle.empty()) guasto("mezzo letto con un profilo senza la colonna");
                if (coincidenza) {
                    const kzero::CardStop& capo = coincidenza->at_start ? k.stops.front() : k.stops.back();
                    const kzero::Place* y = idx.place(capo.place);
                    if (capo.place != coincidenza->place || !y || y->is_private || !y->transfer)
                        guasto("coincidenza fuori da un punto di trasbordo autorizzato alla fine o all'inizio");
                }
            }
            // Il confronto (con le tre scelte) e i documenti fatti dal programma: sempre conformi agli schemi, codici mai ripetuti.
            for (const kzero::DateChoice::Kind scelta : {kzero::DateChoice::Kind::None, kzero::DateChoice::Kind::Activation,
                                                        kzero::DateChoice::Kind::TakenInCharge}) {
                kzero::DateChoices sc;
                sc.file.kind = scelta;
                const kzero::CardsMerge m = kzero::merge_cards(l.pacchetto, p, "CT-SCU", kzero::day_from_ymd(2026, 11, 16), "prova", sc, r);
                if (m.outcomes.size() != r.cards.size()) guasto("schede perse o inventate");
                // K-023 (variante 47): mai una versione scritta senza nessun giorno di servizio.
                for (const auto& [codice, numero] : m.added)
                    for (const kzero::ServiceCard& s : m.cards)
                        for (const kzero::CardVersion& v : s.versions)
                            if (s.code == codice && v.number == numero &&
                                !kzero::first_active_day(kzero::card_calendar(v.card, "", v.valid), v.valid, idx))
                                guasto("versione senza giorni scritta");
                // K-026: un mezzo riconosciuto e' sempre il solo (non ipotetico) con quella targa, dell'azienda ALFA del contratto CT-SCU o
                // in prestito a lei; un mezzo solo con quella targa e dell'azienda e' sempre riconosciuto. Mai un mezzo aggiunto alla prima
                // lettura (il registro di prova e' vuoto).
                if (!m.completed.empty()) guasto("mezzo aggiunto senza registro");
                for (const kzero::CardOutcome& o : m.outcomes) {
                    if (o.kind != kzero::CardOutcome::Kind::New && o.kind != kzero::CardOutcome::Kind::NewVersion) continue;
                    if (!o.vehicle) continue;
                    const std::string chiave = kzero::plate_key(o.vehicle->written);
                    std::vector<const kzero::Vehicle*> stessa;
                    for (const kzero::Vehicle& v : l.pacchetto.vehicles)
                        if (!v.hypothetical && kzero::plate_key(v.plate) == chiave) stessa.push_back(&v);
                    if (o.vehicle->code) {
                        const kzero::Vehicle* v = idx.vehicle(*o.vehicle->code);
                        if (!v || v->hypothetical || stessa.size() != 1 || stessa.front() != v) guasto("mezzo riconosciuto che non e' il solo con quella targa");
                        const bool in_prestito = std::any_of(v->loans.begin(), v->loans.end(), [](const kzero::Loan& x) { return x.company.code == "ALFA"; });
                        if (v->company.code != "ALFA" && !in_prestito) guasto("mezzo di un'altra azienda senza prestito riconosciuto");
                    } else if (stessa.size() == 1 && stessa.front()->company.code == "ALFA") {
                        guasto("mezzo dell'azienda del contratto non riconosciuto");
                    }
                }
                if (scelta == kzero::DateChoice::Kind::None)
                    for (const kzero::CardOutcome& o : m.outcomes)
                        if ((o.kind == kzero::CardOutcome::Kind::New || o.kind == kzero::CardOutcome::Kind::NewVersion) && o.from != kzero::ChoiceFrom::None)
                            guasto("data scelta dal programma");
                // I documenti (lenti: rileggono tutto il pacchetto) con una scelta sola.
                if (m.added.empty() || scelta != kzero::DateChoice::Kind::Activation) continue;
                try {
                    const Lettura d = schede::con_documenti(l, schede::documenti_dopo(l, m.cards, l.pacchetto.removed_cards, m.added, m.removed,
                                                                                       m.cuts, m.new_homes));
                    if (!schede::controlla_elementi(d).empty()) guasto("elementi fatti diversi da quelli della scheda");
                    // K-025: lo stesso file riletto subito e un mese dopo, senza nessuna scelta: ogni scheda scritta e' uguale all'ultima
                    // versione (mai ferma per la data, mai una versione nuova), nessun avviso della lettura per lei, niente da scrivere.
                    const kzero::Index idx2(d.pacchetto);
                    const kzero::CardProfile* p2 = idx2.card_profile(p.code);
                    if (!p2) guasto("profilo perso nella scrittura");
                    const kzero::CardsRead r2 = kzero::read_cards(tab, *p2, idx2, date1904);
                    if (r2.fault != kzero::TableFault::None || r2.cards.size() != r.cards.size()) guasto("rilettura diversa dalla lettura");
                    for (const kzero::Day presa : {kzero::day_from_ymd(2026, 11, 16), kzero::day_from_ymd(2026, 12, 16)}) {
                        const kzero::CardsMerge m2 = kzero::merge_cards(d.pacchetto, *p2, "CT-SCU", presa, "prova", {}, r2);
                        if (m2.outcomes.size() != m.outcomes.size()) guasto("schede perse o inventate nella rilettura");
                        std::set<std::string> uguali;
                        for (std::size_t i = 0; i < m.outcomes.size(); ++i) {
                            if (m.outcomes[i].kind != kzero::CardOutcome::Kind::New) continue;
                            if (m2.outcomes[i].kind != kzero::CardOutcome::Kind::Same) guasto("scheda scritta che riletta non e' uguale");
                            uguali.insert(m2.outcomes[i].nr);
                        }
                        if (!m2.added.empty() || !m2.removed.empty() || !m2.cuts.empty()) guasto("rilettura che scrive qualcosa");
                        // K-026 (D1): con lo stesso pacchetto la rilettura non aggiunge mai il mezzo alla copia.
                        if (!m2.completed.empty()) guasto("rilettura che aggiunge il mezzo con lo stesso pacchetto");
                        for (const kzero::Problem& x : m2.problems)
                            for (const kzero::Param& q : x.params)
                                if (q.name == "scheda" && q.kind == kzero::Param::Kind::Text && uguali.count(q.text))
                                    guasto("avviso della lettura su una scheda uguale");
                    }
                    // K-023: le sospensioni (interruzioni) dentro il periodo del calendario (fuori sarebbe K-CTR-013).
                    for (const kzero::Calendar& c : d.pacchetto.calendars)
                        for (const kzero::Suspension& x : c.suspensions)
                            if (x.range.from < c.range.from || x.range.to > c.range.to || x.range.to < x.range.from)
                                guasto("interruzione non tagliata al periodo della versione");
                } catch (const std::logic_error&) {
                    guasto("documenti fatti dal programma non conformi agli schemi");
                }
            }
        }
    }
}

void scrivi_semi_schede(const std::string& cartella) {
    namespace fs = std::filesystem;
    const std::string k021 = std::string(KZERO_SORGENTI) + "/tests/esempi/k021-schede/";
    fs::create_directories(fs::path(cartella) / "schede-righe");
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-tre-schede", std::ios::binary)
        << testo_di(k021 + "schede.tsv") << "@@\n" << testo_di(k021 + "fermate.tsv") << "@@\n" << testo_di(k021 + "date.tsv");
    // K-023: le schede per disabili con le interruzioni e la coppia in coincidenza (quattro fogli).
    const std::string k023 = std::string(KZERO_SORGENTI) + "/tests/esempi/k023-schede/";
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-k023", std::ios::binary)
        << testo_di(k023 + "schede.tsv") << "@@\n" << testo_di(k023 + "fermate.tsv") << "@@\n" << testo_di(k023 + "date.tsv") << "@@\n"
        << testo_di(k023 + "interruzioni.tsv");
    // K-024: le quattro schede del tipo per scheda (con la colonna dei disabili).
    const std::string k024 = std::string(KZERO_SORGENTI) + "/tests/esempi/k024-schede/";
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-k024", std::ios::binary)
        << testo_di(k024 + "schede.tsv") << "@@\n" << testo_di(k024 + "fermate.tsv") << "@@\n" << testo_di(k024 + "date.tsv") << "@@\n"
        << testo_di(k024 + "interruzioni.tsv");
    // K-025: le quattro schede della rilettura (una gia' finita alla seconda lettura, una in coincidenza, una con Tot Giorni sbagliato).
    const std::string k025 = std::string(KZERO_SORGENTI) + "/tests/esempi/k025-schede/";
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-k025", std::ios::binary)
        << testo_di(k025 + "schede.tsv") << "@@\n" << testo_di(k025 + "fermate.tsv") << "@@\n" << testo_di(k025 + "date.tsv") << "@@\n"
        << testo_di(k025 + "interruzioni.tsv");
    // K-026: le tre schede del mezzo della scheda (la colonna "Mezzo"), e le stesse con le targhe scritte in altri modi: un mezzo dell'altra
    // azienda in prestito per una parte dell'anno, una targa su due mezzi, la targa con la descrizione.
    const std::string k026 = std::string(KZERO_SORGENTI) + "/tests/esempi/k026-schede/";
    const std::string resto = "@@\n" + testo_di(k026 + "fermate.tsv") + "@@\n" + testo_di(k026 + "date.tsv") + "@@\n" + testo_di(k026 + "interruzioni.tsv");
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-k026", std::ios::binary) << testo_di(k026 + "schede.tsv") << resto;
    std::string targhe = testo_di(k026 + "schede.tsv");
    for (const auto& [da, a] : {std::make_pair(std::string("AA 101-AA"), std::string("bb.201.bb")),
                                std::make_pair(std::string("ZZ 999 ZZ"), std::string("AA 102 AA"))})
        targhe.replace(targhe.find(da), da.size(), a);
    const std::string vuota = "Scheda nuova\t\t\n";
    if (targhe.find(vuota) != std::string::npos) targhe.replace(targhe.find(vuota), vuota.size(), "Scheda nuova\t\tAA 103 AA - MARCA 00\n");
    std::ofstream(fs::path(cartella) / "schede-righe" / "seme-k026-targhe", std::ios::binary) << targhe << resto;
}

int prova_semi_schede() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-schede-" + std::to_string(::getpid()));
    scrivi_semi_schede(cartella.string());
    int n = 0;
    for (const auto& e : fs::directory_iterator(cartella / "schede-righe")) {
        const std::string t = testo_di(e.path().string());
        prova("schede-righe", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // Il seme deve essere buono: due schede si leggono, la terza ha un totale sbagliato.
    const std::string k021 = std::string(KZERO_SORGENTI) + "/tests/esempi/k021-schede/";
    const kzero::CardsRead r = kzero::read_cards(tabelle_da_testo(testo_di(k021 + "schede.tsv") + "@@\n" + testo_di(k021 + "fermate.tsv")),
                                                 lettura_schede().pacchetto.card_profiles.at(0), kzero::Index(lettura_schede().pacchetto), false);
    if (r.cards.size() != 3 || r.cards[0].fault || r.cards[1].fault || !r.cards[2].fault) guasto("il seme delle schede non si legge come atteso");
    // K-023: le tre schede per disabili si leggono tutte, la prima con tre interruzioni, la seconda in coincidenza.
    const std::string k023 = std::string(KZERO_SORGENTI) + "/tests/esempi/k023-schede/";
    const kzero::Index idx(lettura_schede().pacchetto);
    const kzero::CardProfile* h = idx.card_profile("PS-CVA-H");
    if (!h) guasto("manca il profilo PS-CVA-H");
    const kzero::CardsRead q = kzero::read_cards(tabelle_da_testo(testo_di(k023 + "schede.tsv") + "@@\n" + testo_di(k023 + "fermate.tsv") + "@@\n" +
                                                                  testo_di(k023 + "date.tsv") + "@@\n" + testo_di(k023 + "interruzioni.tsv")),
                                                 *h, idx, false);
    if (q.cards.size() != 3 || q.cards[0].fault || q.cards[1].fault || q.cards[2].fault || q.cards[0].card.breaks.size() != 3 ||
        !kzero::card_transfer_end(q.cards[1].card, idx))
        guasto("il seme delle schede del K-023 non si legge come atteso");
    // K-024: le quattro schede si leggono con il profilo del K-024 (due con il tipo della regola); con PS-CVA-R le due per disabili si
    // fermano (RT-2 e RT-3 o RT-1 con tipi diversi).
    const std::string k024 = std::string(KZERO_SORGENTI) + "/tests/esempi/k024-schede/";
    const kzero::CardTables t24 = tabelle_da_testo(testo_di(k024 + "schede.tsv") + "@@\n" + testo_di(k024 + "fermate.tsv") + "@@\n" +
                                                   testo_di(k024 + "date.tsv") + "@@\n" + testo_di(k024 + "interruzioni.tsv"));
    const kzero::CardsRead s = kzero::read_cards(t24, *idx.card_profile("PS-CVA-T"), idx, false);
    if (s.cards.size() != 4 || s.cards[0].fault || s.cards[1].fault || s.cards[2].fault || s.cards[3].fault || !s.cards[1].card.chosen ||
        !s.cards[1].card.chosen->from_rule || s.cards[0].card.chosen->from_rule)
        guasto("il seme delle schede del K-024 non si legge come atteso");
    // K-026: le tre schede si leggono con il profilo con la colonna del mezzo; la prima ha la targa, la terza la cella vuota.
    const std::string k026 = std::string(KZERO_SORGENTI) + "/tests/esempi/k026-schede/";
    const kzero::CardsRead w = kzero::read_cards(tabelle_da_testo(testo_di(k026 + "schede.tsv") + "@@\n" + testo_di(k026 + "fermate.tsv") + "@@\n" +
                                                                  testo_di(k026 + "date.tsv") + "@@\n" + testo_di(k026 + "interruzioni.tsv")),
                                                 *idx.card_profile("PS-CVA-M"), idx, false);
    if (w.cards.size() != 3 || w.cards[0].fault || w.cards[1].fault || w.cards[2].fault || !w.cards[0].card.vehicle ||
        w.cards[0].card.vehicle->written != "AA 101-AA" || w.cards[2].card.vehicle)
        guasto("il seme delle schede del K-026 non si legge come atteso");
    return n;
}

// --- K-027: i punti degli utenti dell'elenco -------------------------------------------------------------------------------

namespace {

// Una voce della storia dei punti come testo (dal, regole, giorni): per confrontare i giorni prima e dopo una voce nuova.
std::string firma_voce(const kzero::PointEntry* e) {
    if (!e) return "nessuna voce";
    std::string out = std::to_string(e->from) + (e->rules.empty() ? " nessun punto" : "");
    for (const kzero::PointRule& r : e->rules) {
        out += " | " + r.card_id + " " + r.place.code + " " + std::to_string(r.occurrence) + " v" + std::to_string(r.version) + " ";
        for (int g = 0; g < 7; ++g) out += r.covers(static_cast<kzero::Weekday>(g)) ? '1' : '0';
    }
    return out;
}

}  // namespace

void prova_punti_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    const int righe = static_cast<int>(r.righe.size());
    using Modo = kzero::PointLinesMode;
    using Guasto = kzero::PointLinesFault;
    for (const Modo modo : {Modo::Assign, Modo::Confirm, Modo::NotAttending, Modo::Voice}) {
        const kzero::PointLines a = kzero::parse_point_lines(r.righe, modo);
        const kzero::PointLines b = kzero::parse_point_lines(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.points.size() != b.points.size() || a.consent != b.consent || a.who != b.who ||
            a.note != b.note || a.reason != b.reason || a.nobody != b.nobody)
            guasto("le stesse righe dei punti lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema fuori dalle righe");
        if (a.fault != Guasto::None) continue;
        for (const kzero::PointLine& x : a.points) {
            if (x.card.empty() || x.card.size() > 300 || x.place.empty()) guasto("punto senza scheda o senza luogo accettato");
            if (x.occurrence && (*x.occurrence < 1 || *x.occurrence > 99)) guasto("volta fuori dai limiti accettata");
            if (x.all_days != x.days.empty()) guasto("giorni del punto incoerenti");
            if (x.line < 1 || x.line > righe) guasto("riga del punto fuori dalle righe");
            if (modo == Modo::Confirm && (!x.occurrence || x.user.empty() || x.leg.empty() || x.leg.size() > 100))
                guasto("riga pronta della conferma senza utente, tratta o volta accettata");
            if (modo != Modo::Confirm && (!x.user.empty() || !x.leg.empty())) guasto("utente o tratta fuori dalla conferma");
        }
        if (modo != Modo::Assign && (a.nobody || !a.consent.empty())) guasto("\"nessuno\" o consenso fuori da assegna-punto");
        if (modo != Modo::NotAttending && (a.reason || !a.note.empty())) guasto("motivo o nota fuori da non-frequenta");
        if (modo != Modo::Voice && !a.who.empty()) guasto("\"chi\" fuori dallo sblocco a voce");
        if (modo == Modo::Assign && a.nobody == !a.points.empty()) guasto("\"nessuno\" e i punti insieme, o nessuno dei due");
        if (modo == Modo::Assign && a.nobody && !a.consent.empty()) guasto("consenso con \"nessuno\"");
        if (modo == Modo::Confirm && a.points.empty()) guasto("conferma senza righe accettata");
        if (modo == Modo::NotAttending && (!a.reason || a.note.size() > 2000)) guasto("non-frequenta senza motivo o con la nota troppo lunga");
        if (modo == Modo::Voice && (a.who.empty() || a.who.size() > 300)) guasto("sblocco a voce senza \"chi\" o troppo lungo");
        if (a.consent.size() > 300) guasto("consenso troppo lungo accettato");
    }
    for (const std::string& x : r.righe) {
        const std::optional<kzero::Weekdays> g = kzero::parse_weekdays(x);
        if (g && g->empty()) guasto("giorni della settimana vuoti accettati");
    }
    // La storia: una voce nuova (i punti letti per assegna-punto, dal giorno ricavato dai byte) non cambia mai i giorni prima della sua
    // data, vale da li' in poi e non toglie nessuna voce dalla storia (le voci dopo restano, segnate come sostituite).
    const kzero::PointLines a = kzero::parse_point_lines(r.righe, Modo::Assign);
    if (a.fault != Guasto::None) return;
    const kzero::Day inizio = kzero::day_from_ymd(2026, 9, 1);
    unsigned somma = 0;
    for (std::size_t i = 0; i < n; ++i) somma = somma * 31u + dati[i];
    kzero::PointEntry e;
    e.from = inizio + static_cast<kzero::Day>(somma % 300u);
    e.mark = kzero::ManualMark{"prova", e.from};
    e.consent = a.consent;
    for (const kzero::PointLine& x : a.points) {
        kzero::PointRule pr;
        pr.card_id = x.card;
        pr.place = kzero::Ref{x.place, {}};
        pr.occurrence = x.occurrence.value_or(1);
        pr.all_days = x.all_days;
        pr.days = x.days;
        e.rules.push_back(pr);
    }
    kzero::UserPoints up{"AM", {}, {}};
    for (const auto& [dal, luogo] : {std::make_pair(14, "F-UNO"), std::make_pair(62, "F-DUE"), std::make_pair(200, "F-TRE")}) {
        kzero::PointEntry v;
        v.from = inizio + dal;
        v.mark = kzero::ManualMark{"prima", v.from};
        kzero::PointRule pr;
        pr.card_id = "SCHEDA";
        pr.place = kzero::Ref{luogo, {}};
        v.rules.push_back(pr);
        (void)kzero::add_point_entry(up, v);
    }
    std::vector<std::string> prima;
    for (kzero::Day d = inizio - 5; d < inizio + 320; ++d) prima.push_back(firma_voce(kzero::point_entry_on(up, d)));
    const std::size_t voci = up.history.size();
    const std::vector<kzero::Day> sostituite = kzero::add_point_entry(up, e);
    if (up.history.size() != voci + 1) guasto("la voce nuova ha tolto o aggiunto altre voci della storia");
    for (kzero::Day s : sostituite)
        if (s < e.from) guasto("sostituita una voce che comincia prima della nuova");
    const std::string nuova = firma_voce(&e);
    for (kzero::Day d = inizio - 5; d < inizio + 320; ++d) {
        const std::string ora = firma_voce(kzero::point_entry_on(up, d));
        if (d < e.from && ora != prima[static_cast<std::size_t>(d - (inizio - 5))]) guasto("una voce nuova ha cambiato un giorno prima della sua data");
        if (d >= e.from && ora != nuova) guasto("la voce nuova non vale dalla sua data in poi");
    }
}

void scrivi_semi_punti(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / "punti-campi");
        std::ofstream(fs::path(cartella) / "punti-campi" / nome, std::ios::binary) << testo;
    };
    // Le righe dei quattro comandi, come nelle prove (dati inventati): assegna-punto con le due volte e i giorni, la doppia tratta con il
    // consenso, "nessuno", le righe pronte di kzero proponi-punti, non-frequenta e lo sblocco a voce.
    scrivi("seme-assegna", "punto: SCH-4000901-1 / F-LAGOBELLO / 2 / lunedi, mercoledi\npunto: SCH-4000901-1 / F-LAGOBELLO / 1 / martedi,giovedi,venerdi\n");
    scrivi("seme-doppia", "punto: 7d2a9c10-27aa-4b1e-9c00-000000000903 / F-PRADELLO\npunto: SCH-4000903-1 / F-CASTELROVO / 1 / venerdi\n"
                          "consenso: mail del committente del 3/11 (prova)\n");
    scrivi("seme-nessuno", "nessuno\n");
    scrivi("seme-conferma", "U-000001 AM: SCH-4000901-1 / F-LAGOBELLO / 1\nU-000002 AM: SCH-4000901-1 / F-PRADELLO / 1 / martedi, mercoledi\n");
    scrivi("seme-non-frequenta", "motivo: famiglia\nnota: la famiglia lo accompagna (prova)\n");
    scrivi("seme-a-voce", "chi: la mamma al telefono (prova)\n");
}

int prova_semi_punti() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-punti-" + std::to_string(::getpid()));
    scrivi_semi_punti(cartella.string());
    int n = 0;
    for (const auto& x : fs::directory_iterator(cartella / "punti-campi")) {
        const std::string t = testo_di(x.path().string());
        prova("punti-campi", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // I semi devono essere buoni: ognuno si legge senza problemi nel suo comando.
    const auto righe = [](const std::string& t) { return campi::leggi_testo(t).righe; };
    using Modo = kzero::PointLinesMode;
    const kzero::PointLines as = kzero::parse_point_lines(righe("punto: SCH-4000901-1 / F-LAGOBELLO / 2 / lunedi, mercoledi\n"), Modo::Assign);
    const kzero::PointLines co = kzero::parse_point_lines(righe("U-000001 AM: SCH-4000901-1 / F-LAGOBELLO / 1\n"), Modo::Confirm);
    const kzero::PointLines nv = kzero::parse_point_lines(righe("motivo: altro mezzo\n"), Modo::NotAttending);
    const kzero::PointLines vo = kzero::parse_point_lines(righe("chi: la mamma al telefono (prova)\n"), Modo::Voice);
    if (as.fault != kzero::PointLinesFault::None || as.points.size() != 1 || as.points[0].occurrence != 2 || as.points[0].all_days ||
        co.fault != kzero::PointLinesFault::None || co.points.size() != 1 || co.points[0].user != "U-000001" ||
        nv.fault != kzero::PointLinesFault::None || nv.reason != kzero::NotAttendingReason::OtherVehicle || vo.fault != kzero::PointLinesFault::None)
        guasto("i semi dei punti non si leggono come atteso");
    // I semi dei file del K-027 nei bersagli del pacchetto: l'elenco alla versione 3 (con i punti, chi non frequenta e gli sblocchi per
    // giorni) e lo stradario si leggono, i punti restano.
    const std::string semi = std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-elenco_utenti.json/";
    for (const auto& x : fs::directory_iterator(semi)) {
        const std::string t = testo_di(x.path().string());
        prova("pacchetto-elenco_utenti.json", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
        Lettura l = base_senza("elenco_utenti.json");
        leggi_file("elenco_utenti.json", t, l);
        std::size_t punti = 0, fermi = 0, sblocchi = 0;
        for (const kzero::ClientList& c : l.pacchetto.client_lists)
            for (const kzero::ListUser& u : c.users) {
                punti += u.points.size();
                fermi += u.not_attending.size();
                for (const kzero::ListUserUnlock& s : u.unlocks) sblocchi += s.all_days ? 0 : 1;
            }
        if (!l.usato("elenco_utenti.json") || punti == 0 || fermi == 0 || sblocchi == 0)
            guasto("il seme dell'elenco alla versione 3 non si legge come atteso: " + x.path().filename().string());
    }
    const std::string stradario = testo_di(std::string(KZERO_SORGENTI) + "/tests/esempi/k027-punti/stradari.json");
    prova("pacchetto-stradari.json", reinterpret_cast<const std::uint8_t*>(stradario.data()), stradario.size());
    Lettura l = base_senza("stradari.json");
    leggi_file("stradari.json", stradario, l);
    if (l.pacchetto.street_tables.size() != 1 || l.pacchetto.street_tables[0].rows.size() != 4) guasto("lo stradario di prova non si legge come atteso");
    return n + 1;
}

// --- K-028: le righe di kzero limite-posti e kzero scelta-giro ---------------------------------------------------------------

void prova_giri_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    const int righe = static_cast<int>(r.righe.size());
    using Modo = kzero::GiriLinesMode;
    for (const Modo modo : {Modo::Limit, Modo::Choice}) {
        const kzero::GiriLines a = kzero::parse_giri_lines(r.righe, modo);
        const kzero::GiriLines b = kzero::parse_giri_lines(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.seats != b.seats || a.note != b.note || a.way != b.way || a.vehicle != b.vehicle)
            guasto("le stesse righe dei giri lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema fuori dalle righe");
        if (a.fault != kzero::GiriLinesFault::None) continue;
        if (modo == Modo::Limit && (!a.seats || *a.seats < 1 || *a.seats > 999)) guasto("limite senza posti o fuori dai limiti accettato");
        if (modo == Modo::Limit && (a.way || a.vehicle)) guasto("strada o mezzo in un limite");
        if (a.note.size() > 2000) guasto("nota troppo lunga accettata");
        if (modo == Modo::Choice && (!a.way || a.seats || !a.note.empty())) guasto("scelta senza strada, o con i posti o la nota, accettata");
        if (a.vehicle && (a.way != kzero::GiroWay::BiggerVehicle || a.vehicle->empty() || a.vehicle->size() > 64))
            guasto("mezzo accettato senza la strada del mezzo piu' grande, o fuori dai limiti");
    }
}

void scrivi_semi_giri(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / "giri-campi");
        std::ofstream(fs::path(cartella) / "giri-campi" / nome, std::ios::binary) << testo;
    };
    // Le righe dei due comandi, come nelle prove (dati inventati).
    scrivi("seme-limite", "posti: 15\nnota: un sedile rotto (prova)\n");
    scrivi("seme-salgono-tutti", "strada: salgono_tutti\n");
    scrivi("seme-mezzo", "strada: mezzo piu' grande\nmezzo: ALFA-05\n");
    scrivi("seme-secondo-giro", "strada: secondo_giro\n");
}

int prova_semi_giri() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-giri-" + std::to_string(::getpid()));
    scrivi_semi_giri(cartella.string());
    int n = 0;
    for (const auto& x : fs::directory_iterator(cartella / "giri-campi")) {
        const std::string t = testo_di(x.path().string());
        prova("giri-campi", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    const auto righe = [](const std::string& t) { return campi::leggi_testo(t).righe; };
    const kzero::GiriLines li = kzero::parse_giri_lines(righe("posti: 15\nnota: un sedile rotto (prova)\n"), kzero::GiriLinesMode::Limit);
    const kzero::GiriLines sc = kzero::parse_giri_lines(righe("strada: mezzo piu' grande\nmezzo: ALFA-05\n"), kzero::GiriLinesMode::Choice);
    if (li.fault != kzero::GiriLinesFault::None || li.seats != 15 || sc.fault != kzero::GiriLinesFault::None ||
        sc.way != kzero::GiroWay::BiggerVehicle || sc.vehicle != "ALFA-05")
        guasto("i semi dei giri non si leggono come atteso");
    // Il seme di giri.json nel bersaglio del pacchetto: si legge, con i limiti e le scelte.
    const std::string semi = std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-giri.json/";
    for (const auto& x : fs::directory_iterator(semi)) {
        const std::string t = testo_di(x.path().string());
        prova("pacchetto-giri.json", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
        Lettura l = base_senza("giri.json");
        leggi_file("giri.json", t, l);
        if (!l.usato("giri.json") || l.pacchetto.seat_limits.size() != 3 || l.pacchetto.giro_choices.size() != 3)
            guasto("il seme di giri.json non si legge come atteso: " + x.path().filename().string());
    }
    return n;
}

// --- K-029: le righe delle schede della ditta -----------------------------------------------------------------------------------

void prova_ditta_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    const int righe = static_cast<int>(r.righe.size());
    using Modo = kzero::CompanyLinesMode;
    for (const Modo modo : {Modo::Card, Modo::State, Modo::Which}) {
        const kzero::CompanyCardLines a = kzero::parse_company_card_lines(r.righe, modo);
        const kzero::CompanyCardLines b = kzero::parse_company_card_lines(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.field != b.field || a.edits.size() != b.edits.size() || a.stops.has_value() != b.stops.has_value())
            guasto("le stesse righe delle schede della ditta lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema fuori dalle righe");
        if (a.fault != kzero::CompanyLinesFault::None) continue;
        if (modo != Modo::Card && (a.stops || !a.edits.empty() || a.schools || a.period)) guasto("valori della scheda in un comando di stato o di scelta");
        if (modo == Modo::Which && (a.how || a.to_whom)) guasto("come o a chi nella scelta");
        if (a.stops && !a.edits.empty()) guasto("fermate intere e modifiche a pezzi accettate insieme");
        if ((a.name && a.name->size() > 300) || (a.moment && a.moment->size() > 300) || (a.how && a.how->size() > 300))
            guasto("testo troppo lungo accettato");
        if (modo != Modo::Card) continue;
        // Da zero, su una scheda vuota con il demo: una scheda scritta deve tornare.
        static const std::string file_ditta = "schede_ditta.json";
        const Lettura& base = base_senza(file_ditta);
        const kzero::Index idx(base.pacchetto);
        kzero::Card k;
        kzero::CompanyVersion cv;
        std::string nome;
        const kzero::CompanyCardApply x = kzero::apply_company_card_lines(k, cv, nome, a, true, "ALFA", idx);
        if (x.refusal == kzero::CompanyCardApply::Refusal::None) {
            kzero::Card copia = k;
            if (kzero::company_card_prepare(copia, idx).kind != kzero::CompanyCardFault::Kind::None) guasto("scheda della ditta che non torna accettata");
            if (k.schools.empty() || k.stops.size() < 2) guasto("scheda della ditta senza scuole o fermate accettata");
        } else if (!k.stops.empty() || !nome.empty()) {
            guasto("scheda della ditta cambiata anche se rifiutata");
        }
    }
}

void scrivi_semi_ditta(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / "ditta-campi");
        std::ofstream(fs::path(cartella) / "ditta-campi" / nome, std::ios::binary) << testo;
    };
    // Le righe dei comandi, come nelle prove (dati inventati: luoghi e scuole del demo).
    scrivi("seme-da-zero", "nome: navetta di prova\nverso: andata\nscuole: SC-PRIM\nperiodo: 2026-11-23 2027-06-12\ncadenza: giorni_segnati\n"
                           "giorni: lunedi, martedi\ncalendario: CAL-SCUOLA\nmezzo: nessuno\nliberta: fissa 10\ntipo: scolastico / studenti\n"
                           "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0\nfermata: 07:50 / SC-PRIM / scende 4 / km 6,5\n");
    scrivi("seme-a-pezzi", "sposta fermata: F-CASTELROVO prima F-PRADELLO/1\norario: F-CASTELROVO 07:00\naggiungi fermata dopo F-LAGOBELLO: 07:30 / "
                           "SC-PRIM / scende 10 / km 4,0\nscendono: L-PRIM/2 6\ntogli fermata: F-MONTEBRINO\nkm: F-PRADELLO/2 pieni -\n");
    scrivi("seme-stato", "come: mail\na chi: ufficio di prova\n");
    scrivi("seme-scelta", "vale: committente\n");
}

int prova_semi_ditta() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-ditta-" + std::to_string(::getpid()));
    scrivi_semi_ditta(cartella.string());
    int n = 0;
    for (const auto& x : fs::directory_iterator(cartella / "ditta-campi")) {
        const std::string t = testo_di(x.path().string());
        prova("ditta-campi", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // La scheda da zero del seme si scrive davvero (non solo "nessun guasto").
    const auto righe = [](const std::string& t) { return campi::leggi_testo(t).righe; };
    const kzero::CompanyCardLines z = kzero::parse_company_card_lines(
        righe("verso: andata\nscuole: SC-PRIM\nperiodo: 2026-11-23 2027-06-12\ncadenza: giorni_segnati\ngiorni: lunedi\ncalendario: CAL-SCUOLA\n"
              "liberta: libera\ntipo: scolastico / studenti\nfermata: 07:30 / F-PRADELLO / sale 4\nfermata: 07:50 / SC-PRIM / scende 4\n"),
        kzero::CompanyLinesMode::Card);
    static const std::string file_ditta = "schede_ditta.json";
    const Lettura& base = base_senza(file_ditta);
    kzero::Card k;
    kzero::CompanyVersion cv;
    std::string nome;
    if (z.fault != kzero::CompanyLinesFault::None ||
        kzero::apply_company_card_lines(k, cv, nome, z, true, "ALFA", kzero::Index(base.pacchetto)).refusal != kzero::CompanyCardApply::Refusal::None)
        guasto("il seme delle schede della ditta non si scrive come atteso");
    // Il seme di schede_ditta.json nel bersaglio del pacchetto: si legge, con le due schede.
    const std::string semi = std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-schede_ditta.json/";
    for (const auto& x : fs::directory_iterator(semi)) {
        const std::string t = testo_di(x.path().string());
        prova("pacchetto-schede_ditta.json", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
        Lettura l = base_senza("schede_ditta.json");
        leggi_file("schede_ditta.json", t, l);
        int ditta = 0;
        for (const kzero::ServiceCard& s : l.pacchetto.service_cards) ditta += s.company() ? 1 : 0;
        if (!l.usato("schede_ditta.json") || ditta != 2) guasto("il seme di schede_ditta.json non si legge come atteso: " + x.path().filename().string());
    }
    return n;
}

// --- K-045: le righe dei comandi delle linee --------------------------------------------------------------------------------------

namespace {
// Il demo con il registro del seme (tests/fuzz/semi/pacchetto-linee.json), letto una volta sola: due linee, tre versioni di corsa.
const std::string kSemeLinee = "/tests/fuzz/semi/pacchetto-linee.json/seme-k045.json";
const Lettura& base_linee() {
    static const Lettura base = [] {
        Lettura l = base_senza("linee.json");
        leggi_file("linee.json", testo_di(std::string(KZERO_SORGENTI) + kSemeLinee), l);
        if (!l.usato("linee.json")) guasto("il seme di linee.json non si legge");
        return l;
    }();
    return base;
}
std::string registro_scritto(const kzero::LineRegister& r) { return linee::registro(r).dump(); }
// K-046: le righe di una deviazione, su ogni versione del seme: accettata torna, sta nel registro, si rilegge uguale e i suoi elementi si fanno.
void prova_deviazione(const kzero::LineInput& a, const Lettura& base, const kzero::Index& idx) {
    for (std::size_t t = 0; t < base.pacchetto.line_register.trips.size(); ++t)
        for (std::size_t k = 0; k < base.pacchetto.line_register.trips[t].versions.size(); ++k) {
            kzero::LineRegister reg = base.pacchetto.line_register;
            kzero::LineTrip& corsa = reg.trips[t];
            const kzero::LineTripVersion& v = corsa.versions[k];
            kzero::LineDeviation d;
            static_cast<kzero::LineTripBody&>(d) = v;
            d.number = 1000;
            d.version = v.number;
            d.from = a.from ? std::clamp(*a.from, v.valid.from, v.valid.to) : v.valid.from;
            if (a.to && *a.to >= d.from) d.to = *a.to;
            d.reason = a.reason ? *a.reason : "Prova";
            d.mark = v.mark;
            d.trip = "C-PROVA-D";
            d.calendar = "CAL-PROVA-D";
            kzero::LineTripVersion x = kzero::line_deviation_as_version(v, d);
            const kzero::LineApply y = kzero::apply_line_input(x, a, false, reg, idx);
            if (y.refusal != kzero::LineApply::Refusal::None) continue;
            if (x.base != v.base) guasto("una deviazione ha cambiato il calendario di base");
            static_cast<kzero::LineTripBody&>(d) = x;
            if (a.days) d.days = *a.days;
            if (kzero::line_content_fault(kzero::line_deviation_as_version(v, d), reg, idx).fault != kzero::LineContentFault::None) guasto("deviazione che non torna accettata");
            corsa.deviations.push_back(d);
            const std::string dopo = registro_scritto(reg);
            Lettura riletta = base_senza("linee.json");
            leggi_file("linee.json", dopo, riletta);
            if (!riletta.usato("linee.json")) guasto("il registro con la deviazione non rispetta lo schema");
            if (registro_scritto(riletta.pacchetto.line_register) != dopo) guasto("il registro con la deviazione non si rilegge uguale");
            (void)linee::elementi(reg);
        }
}
// K-048: un'interruzione con la sua conferma e le sue scelte, nel registro del seme: rispetta lo schema e si rilegge uguale.
void prova_interruzione(const kzero::LineInput& a, const Lettura& base) {
    kzero::LineRegister reg = base.pacchetto.line_register;
    kzero::LineInterruption i;
    i.from = a.from.value_or(reg.trips.front().versions.front().valid.from);
    if (a.to && *a.to >= i.from) i.to = *a.to;
    i.by = a.by.value_or(i.by);
    i.reason = a.reason.value_or("prova");
    i.mark = reg.trips.front().mark;
    i.choices = a.choices;
    if (a.confirmed_from && a.confirmed_when) i.confirmation = kzero::LineConfirmation{*a.confirmed_from, a.confirmed_when->first, a.confirmed_when->second};
    i.edits.push_back({i.mark, {"conferma"}, i.confirmation});
    reg.trips.front().interruptions = {i};
    const std::string dopo = registro_scritto(reg);
    Lettura riletta = base_senza("linee.json");
    leggi_file("linee.json", dopo, riletta);
    if (!riletta.usato("linee.json")) guasto("il registro con l'interruzione non rispetta lo schema");
    if (registro_scritto(riletta.pacchetto.line_register) != dopo) guasto("il registro con l'interruzione non si rilegge uguale");
}
}  // namespace

// K-049: le righe dei turni tra quelle delle linee ("turno T-1: non la fa", "turni: come proposto"). Ogni riga va da una parte sola, con il suo numero.
namespace {
void prova_righe_dei_turni(const std::vector<std::string>& righe) {
    namespace se = kzero::api::seguono;
    const auto leggi = [&](std::optional<se::Divise>& out) -> std::string {
        try {
            out = se::dividi(righe);
        } catch (const kzero::api::turni::RigaSbagliata& e) {
            if (e.riga < 1 || e.riga > static_cast<int>(righe.size())) guasto("riga del problema fuori dalle righe");
            return std::to_string(e.riga) + e.what();
        }
        return std::string();
    };
    std::optional<se::Divise> a, b;
    if (leggi(a) != leggi(b) || a.has_value() != b.has_value()) guasto("le stesse righe dei turni lette in due modi diversi");
    if (!a) return;
    std::set<int> numeri(a->numeri.begin(), a->numeri.end());
    for (const se::Riga& x : a->turni) numeri.insert(x.numero);
    for (const se::RigaDellAttivita& x : a->attivita) numeri.insert(x.pezzo.riga);
    for (const int x : {a->come_proposto, a->margine})
        if (x) numeri.insert(x);
    if (a->linea.size() != a->numeri.size() || numeri.size() != righe.size() || (!numeri.empty() && (*numeri.begin() != 1 || *numeri.rbegin() != static_cast<int>(righe.size()))))
        guasto("una riga persa, o contata due volte");
}
}  // namespace

void prova_linee_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    const int righe = static_cast<int>(r.righe.size());
    prova_righe_dei_turni(r.righe);
    const Lettura& base = base_linee();
    const kzero::Index idx(base.pacchetto);
    using Modo = kzero::LineInputMode;
    for (const Modo modo : {Modo::NewLine, Modo::NewTrip, Modo::ChangeTrip, Modo::CorrectVersion, Modo::CorrectTrip, Modo::CorrectLine, Modo::Lot, Modo::NewDeviation,
                            Modo::CorrectDeviation, Modo::NewInterruption, Modo::CorrectInterruption, Modo::ExtraDays, Modo::Confirmation}) {
        const kzero::LineInput a = kzero::parse_line_input(r.righe, modo);
        const kzero::LineInput b = kzero::parse_line_input(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.field != b.field || a.edits.size() != b.edits.size() || a.stops.has_value() != b.stops.has_value())
            guasto("le stesse righe delle linee lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema fuori dalle righe");
        if (a.fault != kzero::LineInputFault::None) continue;
        const bool deviazione = modo == Modo::NewDeviation || modo == Modo::CorrectDeviation;                                       // K-046
        const bool ferma = modo == Modo::NewInterruption || modo == Modo::CorrectInterruption || modo == Modo::ExtraDays || modo == Modo::Confirmation;
        const bool interruzione = modo == Modo::NewInterruption || modo == Modo::CorrectInterruption;   // K-048
        if ((a.confirmed_from || a.confirmed_when) && !interruzione && modo != Modo::Confirmation) guasto("una conferma in un altro comando");
        if ((a.view_set || a.hours_set || a.no_trips_set) && !interruzione) guasto("le scelte di un'interruzione in un altro comando");
        if ((a.confirmed_from && (a.confirmed_from->empty() || a.confirmed_from->size() > 300)) || (a.confirmed_when && (a.confirmed_when->second < 0 || a.confirmed_when->second >= 1440)))
            guasto("una conferma fuori dai limiti accettata");
        if ((a.reason && (!(deviazione || ferma) || a.reason->empty() || a.reason->size() > 300)) || ((a.to_open || a.by || a.days_of_version) && !(deviazione || ferma)))
            guasto("valori di un cambio temporaneo in un altro comando");
        if (deviazione && a.base) guasto("il calendario di base in una deviazione: e' sempre quello della versione");
        if (deviazione) {
            prova_deviazione(a, base, idx);
            continue;
        }
        if (ferma) {
            if (a.lines || a.base || a.days || a.stops || !a.edits.empty() || a.connections || a.totals_set || a.name) guasto("contenuto in un'interruzione o in una data");
            if (a.to && a.to_open) guasto("una fine scritta e aperta insieme");
            if (interruzione) prova_interruzione(a, base);
            continue;
        }
        const bool versione = modo != Modo::CorrectTrip && modo != Modo::CorrectLine && modo != Modo::Lot;
        if (!versione && (a.from || a.to || a.lines || a.base || a.days || a.stops || !a.edits.empty() || a.connections || a.totals_set))
            guasto("valori della versione in un comando che non la cambia");
        if ((modo == Modo::NewLine || modo == Modo::NewTrip) && !a.edits.empty()) guasto("modifiche a pezzi in una corsa nuova");
        if (modo == Modo::ChangeTrip && a.from) guasto("\"dal\" sull'ingresso di un cambio: il giorno e' un parametro");
        if (modo != Modo::NewLine && modo != Modo::CorrectLine && (a.lot_set || a.external)) guasto("lotto o codici della linea in un altro comando");
        if (a.stops && !a.edits.empty()) guasto("fermate intere e modifiche a pezzi accettate insieme");
        if ((a.name && a.name->size() > 300) || (a.trip_name && a.trip_name->size() > 300) || (a.note && a.note->size() > 2000)) guasto("testo troppo lungo accettato");
        if (!versione) continue;
        const bool nuova = modo == Modo::NewLine || modo == Modo::NewTrip;
        // Da zero, o su ogni versione del seme: una versione accettata torna, rispetta lo schema e si rilegge uguale; se rifiutata non cambia niente.
        for (std::size_t t = 0; t < base.pacchetto.line_register.trips.size(); ++t)
            for (std::size_t k = 0; k < base.pacchetto.line_register.trips[t].versions.size(); ++k) {
                if (nuova && (t || k)) continue;
                kzero::LineRegister reg = base.pacchetto.line_register;
                kzero::LineTripVersion& v = reg.trips[t].versions[k];
                if (nuova) {
                    if (!a.from || !a.to || *a.to < *a.from) continue;
                    kzero::LineTripVersion vuota;
                    vuota.number = v.number;
                    vuota.valid = {*a.from, *a.to};
                    vuota.mark = v.mark;
                    vuota.trip = v.trip;
                    vuota.calendar = v.calendar;
                    if (modo == Modo::NewLine) vuota.lines = {kzero::LinePart{kzero::Ref{"LN-000001", {}}, std::nullopt, std::nullopt, {}}};
                    v = vuota;
                }
                const std::string prima = nuova ? std::string() : registro_scritto(reg);
                const kzero::LineApply x = kzero::apply_line_input(v, a, nuova, reg, idx);
                if (x.refusal != kzero::LineApply::Refusal::None) {
                    if (!nuova && registro_scritto(reg) != prima) guasto("versione cambiata anche se rifiutata");
                    if (nuova && !v.stops.empty()) guasto("versione nuova riempita anche se rifiutata");
                    continue;
                }
                if (kzero::line_content_fault(v, reg, idx).fault != kzero::LineContentFault::None) guasto("versione che non torna accettata");
                if (!nuova && x.what.empty() != (registro_scritto(reg) == prima)) guasto("quello che cambia non e' quello che il comando dice");
                const std::string dopo = registro_scritto(reg);
                Lettura riletta = base_senza("linee.json");
                leggi_file("linee.json", dopo, riletta);
                if (!riletta.usato("linee.json")) guasto("il registro scritto non rispetta lo schema");
                if (registro_scritto(riletta.pacchetto.line_register) != dopo) guasto("il registro scritto non si rilegge uguale");
                (void)linee::elementi(reg);
                if (kzero::line_loaded_km(v).km < 0 || kzero::line_empty_km(v).km < 0) guasto("km negativi");
            }
    }
}

void prova_turni_campi(const std::uint8_t* dati, std::size_t n) {
    namespace tu = kzero::api::turni;
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) return;
    static const Lettura base = leggi_pacchetto(PacchettoIncorporato("esempi/demo"));
    static const kzero::Index idx(base.pacchetto);
    for (const tu::Righe modo : {tu::Righe::Nuovo, tu::Righe::Cambia, tu::Righe::Versione, tu::Righe::Turno}) {
        const auto leggi = [&](std::optional<tu::RigheDelTurno>& out) -> std::string {
            try {
                out = tu::leggi_righe(r.righe, modo);
            } catch (const tu::RigaSbagliata& e) {
                if (e.riga < 1 || e.riga > static_cast<int>(r.righe.size())) guasto("riga del problema fuori dalle righe");
                return std::to_string(e.riga) + e.what();
            }
            return std::string();
        };
        std::optional<tu::RigheDelTurno> a, b;
        if (leggi(a) != leggi(b) || a.has_value() != b.has_value()) guasto("le stesse righe dei turni lette in due modi diversi");
        if (!a) continue;
        if (!a->elementi.empty() && !a->pezzi.empty()) guasto("elementi interi e modifiche a pezzi accettati insieme");
        if (modo == tu::Righe::Turno && (!a->elementi.empty() || !a->pezzi.empty() || a->mezzo || a->calendario)) guasto("contenuto in un comando che non lo cambia");
        if (modo != tu::Righe::Versione && (a->dal || a->al || a->giorni)) guasto("date sull'ingresso di un comando che le vuole nei parametri");
        for (const kzero::Shift& s : base.pacchetto.shifts) {
            kzero::Package p;
            p.shifts = {s};
            kzero::ShiftVersion& v = p.shifts[0].versions[0];
            const JsonDati prima = tu::contenuto_json(v);
            std::vector<std::string> cosa;
            try {
                tu::applica(v, *a, s, idx, cosa);
            } catch (const tu::RigaNonAmmessa&) {
                continue;
            }
            if (cosa.empty() != (tu::contenuto_json(v) == prima)) guasto("quello che cambia non e' quello che il comando dice");
            if (v.items.empty()) guasto("un turno senza elementi accettato");
            for (std::size_t k = 0; k < v.items.size(); ++k) {
                const tu::Orari o = tu::orari_di(v.items[k], idx);
                if (!o.inizio || !o.fine) guasto("un elemento senza orario accettato");
                if (k && *o.inizio < *tu::orari_di(v.items[k - 1], idx).inizio) guasto("elementi non in ordine di orario");
            }
            // Come si indica un elemento: togliendolo cosi' ne resta uno in meno (solo sui turni cambiati, e pochi: il giro resta veloce).
            if (!cosa.empty() && v.items.size() > 1 && v.items.size() < 24)
                for (std::size_t k = 0; k < v.items.size(); ++k) {
                    kzero::ShiftVersion w = v;
                    for (kzero::ShiftItem& i : w.items) i.activity.serves.clear();
                    const std::string come = tu::come_si_indica(w.items, k, idx);
                    std::vector<std::string> c;
                    try {
                        tu::applica(w, tu::leggi_righe({"togli: " + come}, tu::Righe::Cambia), s, idx, c);
                    } catch (const std::runtime_error&) {
                        guasto("un elemento indicato come dice il programma non si trova");
                    }
                    if (w.items.size() + 1 != v.items.size()) guasto("un elemento indicato come dice il programma ne toglie un altro numero");
                }
            const std::string dopo = tu::documento(p).dump();
            Lettura riletta;
            leggi_file("turni.json", dopo, riletta);
            if (!riletta.usato("turni.json")) guasto("il turno scritto non rispetta lo schema");
            if (tu::documento(riletta.pacchetto).dump() != dopo) guasto("il turno scritto non si rilegge uguale");
        }
    }
}

void scrivi_semi_turni(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / "turni-campi");
        std::ofstream(fs::path(cartella) / "turni-campi" / nome, std::ios::binary) << testo;
    };
    scrivi("seme-nuovo", "nome: Mattina\ncalendario: CAL-LV-FER\nmezzo: ALFA-05\ninizio: L-RIMESSA-ALFA\nfine: L-RIMESSA-ALFA\nattivita: PRESA / L-RIMESSA-ALFA / 07:15-07:30\n"
                         "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1,2 / calendario CAL-SCUOLA-LV / giorni martedi / serve a C-LIN-533 / nota Con il / rimorchio\n"
                         "corsa: C-LIN-533\ncorsa: C-LIN-549 / da F-PRADELLO / a F-VALFONDA-PIAZZA 17:04 / assistente azienda\ncompetenze: PEDANA, ELETTRICO\nnota: Turno di prova\n");
    scrivi("seme-a-pezzi", "mezzo: da assegnare\naggiungi corsa: C-LIN-537\naggiungi attivita: PAUSA / L-RIMESSA-ALFA / 10:00-10:30\ntogli: VUOTO 07:35\n"
                           "sostituisci VUOTO 08:58: attivita: VUOTO / F-STAZIONE / verso L-RIMESSA-ALFA / 08:58-09:10\norario: PRESA 07:15 / 07:10-07:20\n");
    scrivi("seme-distinti", "togli: VUOTO 11:40 / calendario CAL-SCUOLA-LV / senza giorni / numero 1\ncompetenze: nessuna\nnota: nessuna\n");
    scrivi("seme-date", "dal: 2026-10-01\nal: nessuno\ngiorni: lunedi, mercoledi\nmezzo: abituale\n");
    scrivi("seme-nome", "nome: nessuno\n");
}

int prova_semi_turni() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-turni-" + std::to_string(::getpid()));
    scrivi_semi_turni(cartella.string());
    int n = 0;
    for (const auto& x : fs::directory_iterator(cartella / "turni-campi")) {
        const std::string t = testo_di(x.path().string());
        prova("turni-campi", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // I semi dei due file nel bersaglio del pacchetto: si leggono, con le versioni e i metri.
    for (const char* f : {"turni.json", "aziende.json"}) {
        const std::string semi = std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-" + f + (std::string(f) == "turni.json" ? "/seme-turni-v2.json" : "/seme-aziende-v7.json");
        const std::string t = testo_di(semi);
        prova(std::string("pacchetto-") + f, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
        Lettura b = base_senza(f);
        leggi_file(f, t, b);
        const bool ok = std::string(f) == "turni.json"
                            ? b.pacchetto.shifts.size() == 5 && b.pacchetto.removed_shifts.size() == 2 && b.pacchetto.seen_shifts.size() == 2
                            : std::any_of(b.pacchetto.company_settings.begin(), b.pacchetto.company_settings.end(), [](const kzero::CompanySettings& x) { return x.same_place_m == 150; });
        if (!b.usato(f) || !ok) guasto(std::string("il seme di ") + f + " non si legge come atteso");
    }
    return n;
}

void scrivi_semi_linee(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / "linee-campi");
        std::ofstream(fs::path(cartella) / "linee-campi" / nome, std::ios::binary) << testo;
    };
    // Le righe dei comandi, come nelle prove (dati inventati: luoghi e calendari del demo).
    scrivi("seme-linea", "nome: Una linea\nlotto: LOTTO-A\ncodice esterno: Trasporti di prova / linea / B12\ncorsa: B-C\ndal: 2026-09-14\nal: 2027-06-10\n"
                         "calendario: CAL-FERIALI\ngiorni: lunedi, martedi\nfermata: 06:03 / F-STAZIONE\nfermata: 06:08 / F-VALFONDA-PIAZZA / transito\n"
                         "fermata: 06:20 / F-CASTELROVO-ALTO / parte 06:21 / km 8,4\nfermata: 06:27 / F-PRADELLO / km 5,1 / km vuoti 0,5\nkm totali: pieni 13,5 / vuoti 0\n");
    scrivi("seme-corsa", "corsa: A-B-C\nlinea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE\nlinea: LN-000001 / da F-STAZIONE / a F-PRADELLO\ndal: 2026-09-19\n"
                         "al: 2027-06-05\ncalendario: CAL-FERIALI\ngiorni: sabato\nfermata: 05:50 / F-LAGOBELLO\nfermata: 06:05 / F-STAZIONE / km 7\n"
                         "fermata: 06:29 / F-PRADELLO / km 13,5\ncoincidenza: F-STAZIONE / aspettare_arrivo 06:00 / treno n. 3\ncodice esterno corsa: nessuno\n");
    scrivi("seme-a-pezzi", "orario: F-STAZIONE 06:00\naggiungi fermata dopo F-STAZIONE: 06:05 / F-CASTELROVO / km 1\ntogli fermata: F-VALFONDA-PIAZZA\n"
                           "parte: F-CASTELROVO-ALTO -\nkm: F-PRADELLO vuoti -\nkm totali: non scritti\ngiorni: tutti\nal: 2027-05-01\n");
    scrivi("seme-sposta", "sposta fermata: F-CASTELROVO-ALTO prima F-VALFONDA-PIAZZA\norario: F-CASTELROVO-ALTO 06:06\ntransito: F-VALFONDA-PIAZZA no\ncoincidenza: nessuna\n");
    scrivi("seme-anello", "togli fermata: F-STAZIONE/2\nlinea: LN-000001 / da F-STAZIONE / a F-PRADELLO\nlinea: LN-000002 / da F-PRADELLO / a F-LAGOBELLO\nnota: prova\n");
    scrivi("seme-lotto", "nome: Lotto A\nnota: Affidato a settembre.\n");
    // I cambi temporanei (K-046).
    scrivi("seme-deviazione", "motivo: Lavori\ngiorni: giovedi\ntogli fermata: F-CASTELROVO-ALTO\nkm: F-PRADELLO pieni 12,0\ntesto esposto: DEVIATA\n");
    scrivi("seme-deviazione-corretta", "dal: 2026-10-06\nal: aperta\ngiorni: della versione\nmotivo: Lavori in piazza\norario: F-STAZIONE 06:00\n");
    scrivi("seme-interruzione", "dal: 2027-02-02\nal: 2027-02-04\ndecisa da: causa esterna\nmotivo: Neve\n");
    scrivi("seme-motivo", "motivo: Fiera\n");
    // La conferma e le scelte (K-048).
    scrivi("seme-conferma", "motivo: Neve\nconfermata da: mail del committente\nconfermata il: 2027-02-01 17:40\ncome si vede: tolta\norario autista: dopo\nsenza corse: non viene\n");
    scrivi("seme-conferma-sola", "confermata da: telefonata\nconfermata il: 2027-02-01 8:05\n");
    // I turni che seguono (K-049).
    scrivi("seme-turni", "orario: F-STAZIONE 05:59\nturno T-UNO versione 2: pezzo: da F-STAZIONE / a F-CASTELROVO 10:18\nturno T-DUE: non la fa\nturni: come proposto\nmargine: accettato\n"
                         "turno T-MATT: orario: VUOTO 05:50 / 05:45-05:53\nturno T-MATT: togli: PRESA 05:40 / vale con C-CL-000001-D1\n"
                         "turno T-MATT: sostituisci VUOTO 05:50: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:45-05:53 / km vuoti 1 / serve a C-CL-000001 / non vale con C-CL-000001-V2\n");
    scrivi("seme-scelte-tolte", "come si vede: dell'azienda\norario autista: dell'azienda\nsenza corse: dell'azienda\nal: aperta\n");
}

int prova_semi_linee() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-linee-" + std::to_string(::getpid()));
    scrivi_semi_linee(cartella.string());
    int n = 0;
    for (const auto& x : fs::directory_iterator(cartella / "linee-campi")) {
        const std::string t = testo_di(x.path().string());
        prova("linee-campi", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
    }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // Le righe a pezzi del seme si applicano davvero alla prima versione (non solo "nessun guasto").
    kzero::LineRegister reg = base_linee().pacchetto.line_register;
    const kzero::Index idx(base_linee().pacchetto);
    const kzero::LineInput in = kzero::parse_line_input(campi::leggi_testo("orario: F-STAZIONE 06:00\ntogli fermata: F-VALFONDA-PIAZZA\n").righe, kzero::LineInputMode::ChangeTrip);
    if (in.fault != kzero::LineInputFault::None ||
        kzero::apply_line_input(reg.trips.at(0).versions.at(0), in, false, reg, idx).refusal != kzero::LineApply::Refusal::None)
        guasto("il seme delle linee non si applica come atteso");
    // Il seme di linee.json nel bersaglio del pacchetto.
    const std::string t = testo_di(std::string(KZERO_SORGENTI) + kSemeLinee);
    prova("pacchetto-linee.json", reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
    if (reg.lines.size() != 2 || reg.trips.size() != 2) guasto("il seme di linee.json non si legge come atteso");
    // K-049: i semi delle versioni nuove si leggono, con i campi nuovi.
    for (const auto& [f, seme] : std::vector<std::pair<std::string, std::string>>{{"linee.json", "seme-k049.json"}, {"aziende.json", "seme-aziende-v9.json"}, {"turni.json", "seme-turni-v3.json"}}) {
        const std::string u = testo_di(std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-" + f + "/" + seme);
        prova("pacchetto-" + f, reinterpret_cast<const std::uint8_t*>(u.data()), u.size());
        ++n;
        Lettura b = base_senza(f);
        leggi_file(f, u, b);
        const kzero::Package& p = b.pacchetto;
        const auto con_condizioni = [](const kzero::Shift& s) {
            return std::any_of(s.versions.front().items.begin(), s.versions.front().items.end(), [](const kzero::ShiftItem& i) { return !i.is_trip && !i.activity.only_with.empty(); }) &&
                   !s.versions.front().edits.empty() && s.versions.front().edits.back().hours_before.size() == 2;
        };
        const bool ok = f == "linee.json"     ? !p.line_register.trips.empty() && p.line_register.trips[0].versions[0].edits.back().previous_stops.size() == p.line_register.trips[0].versions[0].stops.size()
                        : f == "aziende.json" ? std::any_of(p.company_settings.begin(), p.company_settings.end(), [](const kzero::CompanySettings& x) { return x.min_before_departure == 3 && x.sign_days == 21; })
                                              : std::any_of(p.shifts.begin(), p.shifts.end(), con_condizioni);
        if (!b.usato(f) || !ok) guasto("il seme di " + f + " non si legge come atteso");
    }
    return n + 1;
}

// --- K-048: i preavvisi ------------------------------------------------------------------------------------------------------------

void prova_preavvisi_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) return;
    for (const bool con_date : {false, true}) {
        preavvisi::Valori v;
        try {
            v = preavvisi::leggi(r.righe, con_date);
        } catch (const ErroreKZero& e) {
            if (e.definizione().codice != "K-ERR-050") guasto("le righe di un preavviso rifiutate con un altro errore");
            continue;
        }
        if (!con_date && (v.dal || v.al)) guasto("una data in un preavviso nuovo: e' un parametro");
        kzero::TripNotice x;
        x.number = 1;
        x.company = kzero::Ref{"ALFA", {}};
        const kzero::Day oggi = *kzero::day_from_text("2027-02-03");
        x.valid = {v.dal.value_or(oggi), std::max(v.al.value_or(oggi), v.dal.value_or(oggi))};
        x.reason = v.motivo.value_or("prova");
        x.mark = kzero::LineMark{kzero::ManualMark{"prova", oggi}, "TITOLARE"};
        x.edits.push_back({x.mark, {"motivo"}, {}});
        kzero::NoticeRegister reg;
        reg.present = true;
        reg.last = 1;
        reg.notices.push_back(x);
        const std::string testo = preavvisi::documento(reg).dump();
        Lettura riletta = base_senza("preavvisi.json");
        leggi_file("preavvisi.json", testo, riletta);
        if (!riletta.usato("preavvisi.json")) guasto("un preavviso accettato non rispetta lo schema");
        if (preavvisi::documento(riletta.pacchetto.notices).dump() != testo) guasto("un preavviso non si rilegge uguale");
    }
}
void scrivi_semi_preavvisi(const std::string& cartella) {
    namespace fs = std::filesystem;
    fs::create_directories(fs::path(cartella) / "preavvisi-campi");
    const auto scrivi = [&](const std::string& nome, const std::string& testo) { std::ofstream(fs::path(cartella) / "preavvisi-campi" / nome, std::ios::binary) << testo; };
    scrivi("seme-motivo", "motivo: Domani neve\n");
    scrivi("seme-correzione", "dal: 2027-02-03\nal: 2027-02-05\nmotivo: Sciopero\n");
}
int prova_semi_preavvisi() {
    int n = 0;
    for (const char* t : {"motivo: Domani neve\n", "dal: 2027-02-03\nal: 2027-02-05\nmotivo: Sciopero\n"}) {
        prova("preavvisi-campi", reinterpret_cast<const std::uint8_t*>(t), std::string(t).size());
        ++n;
    }
    for (const auto& [f, seme] : std::vector<std::pair<std::string, std::string>>{{"preavvisi.json", "seme-preavvisi-v1.json"}, {"linee.json", "seme-k048.json"}, {"aziende.json", "seme-aziende-v8.json"}}) {
        const std::string t = testo_di(std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-" + f + "/" + seme);
        prova("pacchetto-" + f, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
        ++n;
        Lettura b = base_senza(f);
        leggi_file(f, t, b);
        const kzero::Package& p = b.pacchetto;
        const bool ok = f == "preavvisi.json" ? p.notices.notices.size() == 3 && p.notices.removed.size() == 1 && preavvisi::documento(p.notices) == JsonDati::parse(t)
                        : f == "linee.json"   ? p.line_register.trips.size() == 2 && p.line_register.trips[1].interruptions.size() == 2 && p.line_register.trips[1].interruptions[1].to_reorganize.has_value()
                                              : std::any_of(p.company_settings.begin(), p.company_settings.end(), [](const kzero::CompanySettings& x) { return x.cancelled.no_trips == kzero::NoTripsDay::StaysHome; });
        if (!b.usato(f) || !ok) guasto("il seme di " + f + " non si legge come atteso");
    }
    return n;
}

// --- K-031: le schede persona ------------------------------------------------------------------------------------------------------

namespace {

// Il pacchetto di prova delle schede persona: quello dell'elenco (demo con i codici esterni del K-019), il contratto CT-PERSONE e il profilo
// PSP-CVA di tests/esempi/k031-persone.
const Lettura& lettura_persone() {
    static const Lettura l = [] {
        PacchettoInMemoria m;
        for (const auto& [f, d] : lettura_elenco().documenti) m.file[f] = chiusura::testo_file(d);
        const std::string k031 = std::string(KZERO_SORGENTI) + "/tests/esempi/k031-persone/";
        JsonDati c = JsonDati::parse(m.file.at("contratti.json"));
        // (il documento in una variabile: un ciclo su un pezzo di un temporaneo lo leggerebbe dopo averlo liberato)
        const JsonDati in_piu = JsonDati::parse(testo_di(k031 + "contratti_in_piu.json"));
        for (const JsonDati& x : in_piu.at("contratti")) c.at("contratti").push_back(x);
        m.file["contratti.json"] = c.dump(2);
        m.file["profili_schede_persona.json"] = testo_di(k031 + "profili_schede_persona.json");
        Lettura x = leggi_pacchetto(m);
        if (!x.forma_valida() || x.pacchetto.person_profiles.size() != 1) guasto("pacchetto di prova delle schede persona con errori di forma");
        return x;
    }();
    return l;
}

// Il foglio dal testo (dopo le caselle unite, come lo vede chi lo guarda): righe separate da "a capo", celle da tabulazioni; "#..." un
// numero, "?1" e "?0" una casella vero/falso, "!" una cella che non si legge, "\"\"" un testo vuoto, niente = nessuna cella. Le prime due
// righe sono i titoli; dopo, solo le righe con almeno un valore.
kzero::PersonSheet foglio_persone(const std::string& t) {
    kzero::PersonSheet s;
    std::vector<std::vector<std::optional<kzero::PersonSheetCell>>> righe;
    std::size_t a = 0;
    while (a <= t.size() && righe.size() < 2000) {
        const std::size_t b = std::min(t.find('\n', a), t.size());
        const std::string riga = t.substr(a, b - a);
        std::vector<std::optional<kzero::PersonSheetCell>> x;
        std::size_t c = 0;
        while (x.size() < 200) {
            const std::size_t d = std::min(riga.find('\t', c), riga.size());
            const std::string v = riga.substr(c, d - c);
            std::optional<kzero::PersonSheetCell> cella;
            if (!v.empty()) {
                kzero::PersonSheetCell z;
                if (v == "!") z.kind = kzero::PersonSheetCell::Kind::Unreadable;
                else if (v[0] == '#') z = {kzero::PersonSheetCell::Kind::Number, v.substr(1)};
                else if (v == "?1" || v == "?0") z = {kzero::PersonSheetCell::Kind::Bool, v.substr(1)};
                else z = {kzero::PersonSheetCell::Kind::Text, v == "\"\"" ? std::string() : v};
                cella = z;
            }
            x.push_back(cella);
            if (d >= riga.size()) break;
            c = d + 1;
        }
        righe.push_back(std::move(x));
        if (b == t.size()) break;
        a = b + 1;
    }
    std::size_t colonne = 0;
    for (const auto& r : righe) colonne = std::max(colonne, r.size());
    s.has_titles = !righe.empty();
    const auto titolo = [&](std::size_t r, std::size_t c) {
        if (r >= righe.size() || c >= righe[r].size() || !righe[r][c] || righe[r][c]->kind == kzero::PersonSheetCell::Kind::Unreadable)
            return std::string();
        return kzero::clean_cell(righe[r][c]->text);
    };
    for (std::size_t c = 0; c < colonne; ++c) s.titles.emplace_back(titolo(0, c), titolo(1, c));
    for (std::size_t r = 2; r < righe.size(); ++r) {
        const bool suo = std::any_of(righe[r].begin(), righe[r].end(), [](const std::optional<kzero::PersonSheetCell>& c) {
            return c && (c->kind != kzero::PersonSheetCell::Kind::Text || !kzero::clean_cell(c->text).empty());
        });
        if (!suo) continue;
        kzero::PersonSheet::Row x;
        x.number = static_cast<int>(r + 1);
        x.cells = righe[r];
        x.cells.resize(colonne);
        s.rows.push_back(std::move(x));
    }
    return s;
}

// Il foglio di prova come lo vede chi lo guarda: il testo di tests/esempi/k031-persone/schede.tsv con il valore della prima casella di ogni zona
// unita (unioni.txt, es. "X1:Y1") copiato nelle altre caselle della zona.
std::string foglio_k031_visto() {
    std::vector<std::vector<std::string>> r = righe_tsv_k031();
    const auto ref = [](const std::string& t, std::size_t& riga, std::size_t& col) {
        std::size_t i = 0;
        col = 0;
        while (i < t.size() && t[i] >= 'A' && t[i] <= 'Z') col = col * 26 + static_cast<std::size_t>(t[i++] - 'A' + 1);
        riga = static_cast<std::size_t>(std::stoul(t.substr(i)));
    };
    for (const std::string& u : unioni_k031()) {
        const std::size_t due = u.find(':');
        std::size_t r1 = 0, c1 = 0, r2 = 0, c2 = 0;
        ref(u.substr(0, due), r1, c1);
        ref(u.substr(due + 1), r2, c2);
        for (std::size_t a = r1; a <= r2; ++a)
            for (std::size_t b = c1; b <= c2; ++b) {
                if (r.size() < a) r.resize(a);
                if (r[a - 1].size() < b) r[a - 1].resize(b);
                if (r[r1 - 1].size() < c1) r[r1 - 1].resize(c1);
                r[a - 1][b - 1] = r[r1 - 1][c1 - 1];
            }
    }
    std::string t;
    for (const auto& x : r) {
        for (std::size_t i = 0; i < x.size(); ++i) t += (i ? "\t" : "") + x[i];
        t += "\n";
    }
    return t;
}

bool stessa_lettura(const kzero::PersonCardsRead& a, const kzero::PersonCardsRead& b) {
    if (a.fault != b.fault || a.rows.size() != b.rows.size()) return false;
    for (std::size_t i = 0; i < a.rows.size(); ++i)
        if (a.rows[i].fault != b.rows[i].fault || a.rows[i].number != b.rows[i].number || a.rows[i].name != b.rows[i].name ||
            !kzero::same_person_content(a.rows[i].content, b.rows[i].content))
            return false;
    return true;
}

}  // namespace

void prova_persone_righe(const std::uint8_t* dati, std::size_t n) {
    const Lettura& l = lettura_persone();
    const kzero::Package& p = l.pacchetto;
    const kzero::PersonProfile& pr = p.person_profiles.at(0);
    const kzero::PersonSheet foglio = foglio_persone(std::string(reinterpret_cast<const char*>(dati), n));
    for (const bool date1904 : {false, true}) {
        kzero::PersonSheet f = foglio;
        f.date1904 = date1904;
        const kzero::PersonCardsRead r = kzero::read_person_cards(f, pr, p, "ALFA");
        if (!stessa_lettura(r, kzero::read_person_cards(f, pr, p, "ALFA"))) guasto("lo stesso foglio letto in due modi diversi");
        if (r.fault != kzero::PersonTitleFault::None) continue;
        if (r.rows.size() != f.rows.size()) guasto("righe perse o inventate nella lettura");
        // Una riga letta torna sempre: Numero e persona scritti, periodo in ordine, la casa da un lato solo e il verso da li', almeno un
        // giorno, ogni giorno con l'ora di riferimento, chi fa i viaggi come dice la regola del profilo.
        for (const kzero::PersonRowRead& x : r.rows) {
            if (x.fault != kzero::PersonRowFault::None) continue;
            const kzero::PersonCardContent& k = x.content;
            if (x.number.empty() || x.name.empty() || x.year < 1900 || x.year > 2100) guasto("riga senza Numero, persona o anno accettata");
            if (k.period.to < k.period.from) guasto("periodo rovesciato accettato");
            const bool casa_p = k.departure.kind == kzero::PersonSideKind::Home, casa_a = k.arrival.kind == kzero::PersonSideKind::Home;
            if (casa_p == casa_a) guasto("la casa non da un lato solo accettata");
            if ((k.direction == kzero::Direction::Outbound) != casa_p) guasto("verso diverso da quello dei lati");
            if (k.days.empty()) guasto("riga senza giorni accettata");
            for (std::size_t i = 0; i < k.days.size(); ++i) {
                if (i && k.days[i].day <= k.days[i - 1].day) guasto("giorni fuori ordine o ripetuti");
                const auto o = k.reference(k.days[i].day);
                if (!o || *o < 0 || *o >= 48 * 60) guasto("giorno senza l'ora di riferimento accettato");
            }
            if (k.who != kzero::person_who_from(k.companies, "ALFA", pr.without_companies)) guasto("chi fa i viaggi diverso dalla regola del profilo");
        }
        // La lettura nel pacchetto, poi la stessa riletta: mai una scheda nuova o una versione nuova la seconda volta (uguali o ferme).
        for (const kzero::PersonDateChoice::Kind scelta : {kzero::PersonDateChoice::Kind::None, kzero::PersonDateChoice::Kind::Activation}) {
            kzero::PersonReading lr;
            lr.contract = "CT-PERSONE";
            lr.company = "ALFA";
            lr.client = "CVA";
            lr.profile = pr.code;
            lr.taken = *kzero::day_from_text("2026-09-10");
            lr.reference = "prova";
            lr.user = "TITOLARE";
            lr.file_choice.kind = scelta;
            const kzero::PersonCardsMerge m = kzero::merge_person_cards(p, lr, r);
            if (m.outcomes.size() != r.rows.size()) guasto("esiti diversi dalle righe");
            std::set<kzero::Code> codici;
            for (const kzero::PersonCard& c : m.cards)
                if (!codici.insert(c.code).second) guasto("codice di scheda ripetuto");
            kzero::Package q = p;
            q.person_cards = m.cards;
            q.transported = m.persons;
            q.persons_last_number = m.persons_last;
            q.person_cards_last_number = m.cards_last;
            const kzero::PersonCardsMerge d = kzero::merge_person_cards(q, lr, r);
            for (std::size_t i = 0; i < d.outcomes.size(); ++i) {
                const auto k = d.outcomes[i].kind;
                if (k == kzero::PersonCardOutcome::Kind::New || k == kzero::PersonCardOutcome::Kind::NewVersion)
                    guasto("lo stesso file riletto fa ancora una scheda o una versione nuova");
            }
            if (d.cards.size() != m.cards.size() || d.persons.size() != m.persons.size()) guasto("la rilettura cambia le schede o le persone");
        }
    }
}

void prova_persone_campi(const std::uint8_t* dati, std::size_t n) {
    const campi::Righe r = campi::leggi_testo(std::string(reinterpret_cast<const char*>(dati), n));
    if (r.motivo != campi::Motivo::Nessuno) {
        if (r.riga < 1) guasto("riga fuori dai limiti senza numero");
        return;
    }
    const int righe = static_cast<int>(r.righe.size());
    const Lettura& l = lettura_persone();
    const kzero::Index idx(l.pacchetto);
    using Modo = kzero::PersonLinesMode;
    for (const Modo modo : {Modo::Card, Modo::Name, Modo::Times, Modo::Who, Modo::Suspension, Modo::Delivery, Modo::Derogation, Modo::Home,
                            Modo::Address, Modo::Point, Modo::TimeSeen}) {
        const kzero::PersonLines a = kzero::parse_person_lines(r.righe, modo);
        const kzero::PersonLines b = kzero::parse_person_lines(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.field != b.field || a.days.size() != b.days.size() || a.name != b.name)
            guasto("le stesse righe delle schede persona lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema fuori dalle righe");
        if (a.fault != kzero::PersonLinesFault::None) continue;
        if (modo != Modo::Card && (a.departure || a.arrival || a.companies || a.kind || a.number || a.year))
            guasto("valori della scheda in un altro comando");
        if (modo != Modo::Card && modo != Modo::Times && modo != Modo::Who && !a.days.empty()) guasto("giorni in un comando senza giorni");
        if (modo == Modo::Delivery && a.place && a.home) guasto("casa e luogo insieme nella consegna");
        // K-032: le righe della deroga solo nel suo comando; i giorni senza doppioni, in ordine, e "tutti" da solo; le ore nei limiti. K-033: i
        // giorni anche nella consegna e nel punto.
        // K-037: il motivo anche nel visto sull'ora (kzero orario-visto), dove e' l'unico campo.
        if (modo != Modo::Derogation && (a.from_time || a.to_time)) guasto("valori della deroga in un altro comando");
        if (modo != Modo::Derogation && modo != Modo::TimeSeen && a.motive) guasto("il motivo in un altro comando");
        if (modo == Modo::TimeSeen && (a.name || a.document || a.authorized_by || a.home_code || a.home_none || a.place || a.home ||
                                       a.address_lines.any() || !a.days.empty() || a.weekdays || a.all_days || a.delivery_none))
            guasto("un altro campo nel visto sull'ora");
        if (modo == Modo::TimeSeen && a.motive && a.motive->size() > 300) guasto("testo troppo lungo accettato");
        const bool con_giorni = modo == Modo::Derogation || modo == Modo::Delivery || modo == Modo::Point;
        if (!con_giorni && (a.all_days || a.weekdays)) guasto("giorni della settimana in un comando senza giorni");
        if (con_giorni) {
            if (a.all_days && (!a.weekdays || !a.weekdays->empty())) guasto("\"tutti\" insieme a un giorno");
            if (a.weekdays && !a.all_days && a.weekdays->empty()) guasto("giorni vuoti accettati");
            if (a.weekdays)
                for (std::size_t i = 1; i < a.weekdays->size(); ++i)
                    if (!((*a.weekdays)[i - 1] < (*a.weekdays)[i])) guasto("giorni ripetuti o fuori ordine");
        }
        // K-033: la casa solo nel suo comando ("nessuna" o un codice, mai tutti e due); l'indirizzo solo nella casa, nella correzione e nel
        // punto, un valore vuoto (togliere il campo) solo nella correzione; le coordinate nei limiti; "consegna:" solo nel punto, dove il luogo
        // e' sempre un codice (mai "casa").
        if (modo != Modo::Home && (a.home_code || a.home_none)) guasto("la casa in un altro comando");
        if (a.home_code && a.home_none) guasto("\"casa: nessuna\" insieme a un codice");
        const kzero::PersonLines::AddressLines& ind = a.address_lines;
        if (modo != Modo::Home && modo != Modo::Address && modo != Modo::Point && ind.any()) guasto("l'indirizzo in un altro comando");
        for (const std::optional<std::string>* x : {&ind.name, &ind.legacy, &ind.street, &ind.number, &ind.hamlet, &ind.municipality,
                                                    &ind.postcode, &ind.note})
            if (*x) {
                if ((*x)->empty() && modo != Modo::Address) guasto("campo dell'indirizzo vuoto fuori dalla correzione");
                if ((*x)->size() > 300) guasto("testo troppo lungo accettato");
            }
        if (ind.coord_set && !ind.coord && modo != Modo::Address) guasto("coordinate tolte fuori dalla correzione");
        if (ind.coord && !(ind.coord->lat >= -90.0 && ind.coord->lat <= 90.0 && ind.coord->lon >= -180.0 && ind.coord->lon <= 180.0))
            guasto("coordinate fuori dai limiti accettate");
        if (ind.coord && !ind.coord_set) guasto("coordinate senza la loro riga");
        if (modo != Modo::Point && a.delivery_none) guasto("\"consegna:\" in un altro comando");
        if (modo == Modo::Point && a.home) guasto("la casa come punto fuori casa");
        if (modo == Modo::Derogation) {
            for (const std::optional<kzero::Minutes>& o : {a.from_time, a.to_time})
                if (o && (*o < 0 || *o >= 48 * 60)) guasto("ora della deroga fuori dai limiti accettata");
            if (a.motive && a.motive->size() > 300) guasto("testo troppo lungo accettato");
        }
        if ((a.name && a.name->size() > 300) || (a.document && a.document->size() > 300) || (a.authorized_by && a.authorized_by->size() > 300))
            guasto("testo troppo lungo accettato");
        bool tutti = false, uno = false;
        for (const kzero::PersonDayLine& d : a.days) {
            (d.all ? tutti : uno) = true;
            if (d.time && (*d.time < 0 || *d.time >= 48 * 60)) guasto("ora fuori dai limiti accettata");
        }
        if (tutti && uno) guasto("\"tutti\" insieme a un giorno accettato");
        if (modo != Modo::Card) continue;
        // Una scheda nuova scritta a mano sul pacchetto di prova: se si scrive, torna (la casa da un lato solo, il verso dai lati, i giorni
        // con l'ora di riferimento, il periodo in ordine).
        const kzero::PersonEdit e = kzero::apply_person_lines(nullptr, a, l.pacchetto, idx, nullptr, "ALFA", a.year.value_or(0));
        if (e.fault != kzero::PersonEditFault::None) continue;
        const kzero::PersonCardContent& k = e.content;
        const bool casa_p = k.departure.kind == kzero::PersonSideKind::Home, casa_a = k.arrival.kind == kzero::PersonSideKind::Home;
        if (casa_p == casa_a || (k.direction == kzero::Direction::Outbound) != casa_p) guasto("scheda a mano con i lati che non tornano");
        if (k.period.to < k.period.from) guasto("scheda a mano con il periodo rovesciato");
        if (k.days.empty()) guasto("scheda a mano senza giorni");
        for (const kzero::PersonDayTimes& d : k.days)
            if (!k.reference(d.day)) guasto("scheda a mano con un giorno senza l'ora di riferimento");
        for (const kzero::PersonSide* s : {&k.departure, &k.arrival})
            if (s->kind == kzero::PersonSideKind::Place && !idx.place(s->place)) guasto("scheda a mano con un luogo che non c'e'");
    }
    // K-034: le righe del legame (kzero lega-persona e conferma-legami). Le stesse righe lette due volte danno lo stesso risultato; la riga del
    // problema e' dentro le righe; letta senza problemi: delle regole oppure "nessuno" (mai insieme, mai niente), solo in lega-persona; ogni
    // regola con la scheda e i due luoghi, la riga giusta, la volta da 1 a 99 (1 se non scritta), i giorni mai vuoti; nella conferma la scheda
    // persona e le due volte sempre scritte.
    using LModo = kzero::LinkLinesMode;
    for (const LModo modo : {LModo::Link, LModo::Confirm}) {
        const kzero::LinkLines a = kzero::parse_link_lines(r.righe, modo);
        const kzero::LinkLines b = kzero::parse_link_lines(r.righe, modo);
        if (a.fault != b.fault || a.line != b.line || a.rules.size() != b.rules.size() || a.nobody != b.nobody)
            guasto("le stesse righe del legame lette in due modi diversi");
        if (a.line < 0 || a.line > righe) guasto("riga del problema del legame fuori dalle righe");
        if (a.fault != kzero::LinkLinesFault::None) {
            if (!a.rules.empty()) guasto("regole del legame con un problema");
            continue;
        }
        if (a.nobody == !a.rules.empty()) guasto("legame con regole e \"nessuno\" insieme, o senza niente");
        if (modo == LModo::Confirm && a.nobody) guasto("\"nessuno\" nella conferma");
        for (const kzero::LinkLine& x : a.rules) {
            if (x.line < 1 || x.line > righe) guasto("regola del legame con la riga fuori dalle righe");
            if (x.card.empty() || x.card.size() > 300 || x.board.place.empty() || x.alight.place.empty()) guasto("regola del legame senza scheda o luoghi");
            for (const auto& [scritta, volta] : {std::pair<bool, int>{x.board_occurrence, x.board.occurrence}, {x.alight_occurrence, x.alight.occurrence}})
                if (scritta ? (volta < 1 || volta > 99) : volta != 1) guasto("volta del legame fuori dai limiti");
            if (x.days && x.days->empty()) guasto("regola del legame con i giorni vuoti");
            if ((modo == LModo::Confirm) == x.person_card.empty()) guasto("scheda persona nella riga sbagliata");
            if (modo == LModo::Confirm && (!x.board_occurrence || !x.alight_occurrence)) guasto("riga pronta senza le volte");
            // K-038: la coda del completamento. La parte B come la A (senza giorni); il codice dell'azienda solo con l'altra ditta; "insieme"
            // solo con l'altra ditta segnata (il comando rifiuta).
            if (x.part_b) {
                const kzero::LinkLinePartB& b = *x.part_b;
                if (b.card.empty() || b.card.size() > 300 || b.board.place.empty() || b.alight.place.empty()) guasto("parte B senza scheda o luoghi");
                for (const auto& [scritta, volta] : {std::pair<bool, int>{b.board_occurrence, b.board.occurrence}, {b.alight_occurrence, b.alight.occurrence}})
                    if (scritta ? (volta < 1 || volta > 99) : volta != 1) guasto("volta della parte B fuori dai limiti");
                if (modo == LModo::Confirm && (!b.board_occurrence || !b.alight_occurrence)) guasto("riga pronta con la parte B senza le volte");
            }
            if (x.company && (!x.other_company || x.company->empty())) guasto("azienda dell'altra ditta senza l'altra ditta");
            if (x.both && !x.other_company) guasto("scheda b e altra ditta insieme senza l'altra ditta");
            if (!x.both && x.part_b && x.other_company) guasto("scheda b e altra ditta insieme non segnate");
        }
    }
}

void scrivi_semi_persone(const std::string& cartella) {
    namespace fs = std::filesystem;
    const auto scrivi = [&](const std::string& b, const std::string& nome, const std::string& testo) {
        fs::create_directories(fs::path(cartella) / b);
        std::ofstream(fs::path(cartella) / b / nome, std::ios::binary) << testo;
    };
    // Il foglio di prova (dati inventati), come lo vede chi lo guarda (con le caselle unite), con le convenzioni di foglio_persone.
    scrivi("persone-righe", "seme-schede", foglio_k031_visto());
    // Le righe dei comandi, come nelle prove.
    scrivi("persone-campi", "seme-nuova", "nome: Gialli, Paolo\nnumero: 2001\nanno: 2026\ndal: 2026-10-01\nal: 2027-06-30\npartenza: casa\n"
                                          "via: Via dei Pini 3\ncitta: Pradello\narrivo: L-CENTRO\nlunedi: 09:00\nmercoledi: 09:00\nfa: nostra\n"
                                          "attrezzato: si\naccompagnatore: no\ntipo: disabili / disabili\n");
    scrivi("persone-campi", "seme-orario", "lunedi: confermato\nvenerdi: 08:20\n");
    scrivi("persone-campi", "seme-chi", "tutti: ditta BETA\n");
    scrivi("persone-campi", "seme-sospensione", "motivo: chiusura\n");
    scrivi("persone-campi", "seme-consegna", "verso: ritorno\nluogo: casa\ndocumento: modulo di prova\nautorizzata da: genitore di prova\n");
    scrivi("persone-campi", "seme-nome", "nome: Bianchi, Luca\n");
    scrivi("persone-campi", "seme-deroga", "giorni: lunedi, mercoledi\ndalle: 09:30\nalle: 09:45\nmotivo: terapia del mattino (inventato)\n"
                                           "autorizzata da: responsabile del centro (inventato)\n");
    scrivi("persone-campi", "seme-deroga-tutti", "giorni: tutti\ndalle: 15:40\nalle: 16:00\nmotivo: uscita anticipata\nautorizzata da: famiglia\n");
    // K-033: la casa, la correzione dell'indirizzo, i punti, la consegna con i giorni (dati inventati).
    scrivi("persone-campi", "seme-casa", "casa: CASA-0001\nvia: Via dei Castagni\ncivico: 7\nfrazione: Borgo di sopra\ncomune: Pradello\ncap: 38099\n"
                                         "coordinate: 46.4102, 11.0598\n");
    scrivi("persone-campi", "seme-casa-nessuna", "casa: nessuna\n");
    scrivi("persone-campi", "seme-indirizzo", "civico: 4\ncoordinate: 46.3702, 11.0911\nfrazione: \nnota: \n");
    scrivi("persone-campi", "seme-punto", "verso: andata\nluogo: F-PRADELLO\ngiorni: lunedi\n");
    scrivi("persone-campi", "seme-punto-nuovo", "verso: ritorno\nluogo: PP-05\nnome: casa dei nonni\nvia: Via dei Tigli\ncivico: 12\ncomune: Pradello\n"
                                                "giorni: mercoledi, venerdi\ndocumento: modulo di prova\nautorizzata da: genitore di prova\n"
                                                "consegna: nessuno\n");
    // K-034: le righe del legame (dati inventati).
    scrivi("persone-campi", "seme-legame", "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi\n"
                                           "regola: 8e3b1d20-28bb-4c5f-9d00-000000000933 / PAP-343 / 1 -> L-CENTRO / 2 / giovedi\n");
    scrivi("persone-campi", "seme-legame-nessuno", "nessuno\n");
    scrivi("persone-campi", "seme-conferma-legami", "SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, mercoledi, giovedi\n"
                                                    "SP-000002: SCH-4000932-1 / L-CENTRO / 1 -> PAP-341 / 1\n");
    // K-038: le righe con il completamento della catena A -> B (dati inventati).
    scrivi("persone-campi", "seme-legame-catena", "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / lunedi, giovedi / scheda b: SCH-4000962-1 / "
                                                  "L-TRASB-PONTE -> L-CENTRO\nregola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / mercoledi / altra ditta: BETA\n");
    scrivi("persone-campi", "seme-conferma-catena", "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / "
                                                    "L-TRASB-PONTE / 1 -> L-CENTRO / 1\n");
    // K-037: la riga del visto sull'ora (dati inventati).
    scrivi("persone-campi", "seme-visto-ora", "motivo: la famiglia preferisce arrivare dopo (inventato)\n");
    scrivi("persone-campi", "seme-consegna-giorni", "verso: ritorno\nluogo: F-PRADELLO\ngiorni: tutti\ndocumento: modulo di prova\n"
                                                    "autorizzata da: genitore di prova\n");
}

int prova_semi_persone() {
    namespace fs = std::filesystem;
    const fs::path cartella = fs::temp_directory_path() / ("kzero-semi-persone-" + std::to_string(::getpid()));
    scrivi_semi_persone(cartella.string());
    int n = 0;
    for (const char* b : {"persone-righe", "persone-campi"})
        for (const auto& x : fs::directory_iterator(cartella / b)) {
            const std::string t = testo_di(x.path().string());
            prova(b, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
            ++n;
        }
    std::error_code ec;
    fs::remove_all(cartella, ec);
    // I semi devono essere buoni: il foglio di prova si legge (cinque righe, quattro buone e la 1005 che vuole una scelta) e la scheda a mano
    // si scrive.
    const Lettura& l = lettura_persone();
    const kzero::PersonCardsRead r = kzero::read_person_cards(
        foglio_persone(foglio_k031_visto()), l.pacchetto.person_profiles.at(0), l.pacchetto,
        "ALFA");
    int buone = 0;
    for (const kzero::PersonRowRead& x : r.rows) buone += x.fault == kzero::PersonRowFault::None ? 1 : 0;
    if (r.fault != kzero::PersonTitleFault::None || r.rows.size() != 5 || buone != 5) {
        std::string d;
        for (const kzero::PersonRowRead& x : r.rows) d += " " + x.number + ":" + std::to_string(static_cast<int>(x.fault)) + "@" + x.column_title;
        guasto("il seme del foglio delle schede persona non si legge come atteso (titoli " + std::to_string(static_cast<int>(r.fault)) + " " +
               r.fault_title + ", righe" + d + ")");
    }
    const auto righe = [](const std::string& t) { return campi::leggi_testo(t).righe; };
    const kzero::PersonLines z = kzero::parse_person_lines(
        righe("dal: 2026-10-01\nal: 2027-06-30\npartenza: casa\narrivo: L-CENTRO\nlunedi: 09:00\n"), kzero::PersonLinesMode::Card);
    if (z.fault != kzero::PersonLinesFault::None ||
        kzero::apply_person_lines(nullptr, z, l.pacchetto, kzero::Index(l.pacchetto), nullptr, "ALFA", 0).fault != kzero::PersonEditFault::None)
        guasto("il seme delle schede persona a mano non si scrive come atteso");
    // I semi dei due file nel bersaglio del pacchetto: si leggono, con le schede e le persone.
    for (const char* f : {"profili_schede_persona.json", "schede_persona.json"}) {
        const std::string semi = std::string(KZERO_SORGENTI) + "/tests/fuzz/semi/pacchetto-" + f + "/";
        for (const auto& x : fs::directory_iterator(semi)) {
            const std::string t = testo_di(x.path().string());
            prova(std::string("pacchetto-") + f, reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
            ++n;
            Lettura b = base_senza(f);
            leggi_file(f, t, b);
            const bool ok = std::string(f) == "schede_persona.json" ? b.pacchetto.person_cards.size() == 5 && b.pacchetto.transported.size() == 4
                                                                     : b.pacchetto.person_profiles.size() == 1;
            if (!b.usato(f) || !ok) guasto(std::string("il seme di ") + f + " non si legge come atteso: " + x.path().filename().string());
        }
    }
    return n;
}

bool prova(const std::string& bersaglio, const std::uint8_t* dati, std::size_t n) {
    if (bersaglio == "cassaforte") prova_cassaforte(dati, n);
    else if (bersaglio == "cassaforte-voci") prova_cassaforte_voci(dati, n);
    else if (bersaglio == "registro") prova_registro(dati, n);
    else if (bersaglio == "registro-voci") prova_registro_voci(dati, n);
    else if (bersaglio == "password") prova_password(dati, n);
    else if (bersaglio == "parametri") prova_parametri(dati, n);
    else if (bersaglio == "date-e-orari") prova_date_e_orari(dati, n);
    else if (bersaglio == "elenco-archivio") prova_elenco_archivio(dati, n);
    else if (bersaglio == "elenco-foglio") prova_elenco_foglio(dati, n);
    else if (bersaglio == "elenco-righe") prova_elenco_righe(dati, n);
    else if (bersaglio == "elenco-campi") prova_elenco_campi(dati, n);
    else if (bersaglio == "schede-righe") prova_schede_righe(dati, n);
    else if (bersaglio == "punti-campi") prova_punti_campi(dati, n);
    else if (bersaglio == "giri-campi") prova_giri_campi(dati, n);
    else if (bersaglio == "ditta-campi") prova_ditta_campi(dati, n);
    else if (bersaglio == "persone-righe") prova_persone_righe(dati, n);
    else if (bersaglio == "linee-campi") prova_linee_campi(dati, n);
    else if (bersaglio == "turni-campi") prova_turni_campi(dati, n);
    else if (bersaglio == "preavvisi-campi") prova_preavvisi_campi(dati, n);
    else if (bersaglio == "persone-campi") prova_persone_campi(dati, n);
    else if (bersaglio.rfind("pacchetto-", 0) == 0 && file_dati_per_nome(bersaglio.substr(10)))
        prova_file_del_pacchetto(bersaglio.substr(10), dati, n);
    else return false;
    return true;
}

}  // namespace kzero::fuzz
