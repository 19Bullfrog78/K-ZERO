// K-Zero API - lettura di un pacchetto dati (vedi lettore.hpp e docs/formato-dati.md).
#include "lettore.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <type_traits>

#if defined(__unix__) || defined(__APPLE__)
#define KZERO_LETTURA_POSIX 1
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "cassaforte.hpp"
#include "controlli_catalogo.hpp"
#include "formato_dati.hpp"
#include "registro.hpp"
#include "risorse.hpp"
#include "schede_persona.hpp"
#include "schemi_dati.hpp"
#include "tempo.hpp"
#include "validazione.hpp"

namespace kzero::api {

using namespace kzero;

// --- Sorgenti -------------------------------------------------------------------------------------

std::vector<Sorgente::Voce> CartellaSuDisco::voci() const {
    std::vector<Voce> v;
    std::error_code ec;
    for (auto it = std::filesystem::directory_iterator(cartella_, ec); !ec && it != std::filesystem::directory_iterator();
         it.increment(ec)) {
        std::error_code ec_tipo;
        // is_directory segue i collegamenti e non apre nulla: una "pipe" o un dispositivo non bloccano.
        v.push_back({it->path().filename().string(), it->is_directory(ec_tipo)});
    }
    std::sort(v.begin(), v.end(), [](const Voce& a, const Voce& b) { return a.nome < b.nome; });
    return v;
}

namespace {

// Il percorso "dentro" (gia' risolto, senza collegamenti) sta nella cartella "base" (anche lei risolta)?
bool dentro(const std::filesystem::path& percorso, const std::filesystem::path& base) {
    auto p = percorso.begin();
    for (auto b = base.begin(); b != base.end(); ++b, ++p) {
        if (b->empty()) continue;   // "/" finale della cartella
        if (p == percorso.end() || *p != *b) return false;
    }
    return true;
}

// Legge al massimo "massimo" byte da una funzione che riempie un pezzo di memoria (read del sistema o di un
// flusso): si chiede sempre al piu' quello che manca al massimo piu' uno, cosi' un file che cresce o che non
// finisce mai si ferma subito dopo il massimo.
template <class Leggi>
FileLetto leggi_al_massimo(std::uintmax_t massimo, Leggi leggi_pezzo) {
    FileLetto out;
    std::string testo;
    char pezzo[64 * 1024];
    for (;;) {
        const std::uintmax_t manca = massimo + 1 - testo.size();
        const std::size_t chiesti = static_cast<std::size_t>(std::min<std::uintmax_t>(sizeof pezzo, manca));
        const long long letti = leggi_pezzo(pezzo, chiesti);
        if (letti < 0) return out;   // Illeggibile
        if (letti == 0) break;
        testo.append(pezzo, static_cast<std::size_t>(letti));
        if (testo.size() > massimo) {
            out.esito = FileLetto::Esito::TroppoGrande;
            return out;
        }
    }
    out.esito = FileLetto::Esito::Letto;
    out.testo = std::move(testo);
    return out;
}

// Legge un file che deve essere un file normale (percorso gia' risolto o da seguire), al massimo "massimo" byte: la parte
// comune della lettura blindata dei file del pacchetto e di quella dei file che arrivano da fuori (K-019).
FileLetto leggi_file_normale(const std::filesystem::path& vero, std::uintmax_t massimo) {
    namespace fs = std::filesystem;
    FileLetto out;
    std::error_code ec;
    const fs::file_status tipo = fs::status(vero, ec);
    if (ec) return out;
    if (!fs::is_regular_file(tipo)) {
        out.esito = FileLetto::Esito::NonNormale;
        return out;
    }
#if defined(KZERO_LETTURA_POSIX)
    // O_NONBLOCK: se nel frattempo al posto del file e' comparsa una "pipe", l'apertura non resta in attesa.
    const int fd = ::open(vero.c_str(), O_RDONLY | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return out;
    struct stat st {};
    if (::fstat(fd, &st) != 0) {
        ::close(fd);
        return out;
    }
    if (!S_ISREG(st.st_mode)) {   // quello che e' stato aperto davvero
        ::close(fd);
        out.esito = FileLetto::Esito::NonNormale;
        return out;
    }
    if (st.st_size > 0 && static_cast<std::uintmax_t>(st.st_size) > massimo) {   // non serve leggerlo
        ::close(fd);
        out.esito = FileLetto::Esito::TroppoGrande;
        return out;
    }
    out = leggi_al_massimo(massimo, [fd](char* dove, std::size_t quanti) -> long long {
        for (;;) {
            const ssize_t n = ::read(fd, dove, quanti);
            if (n >= 0) return static_cast<long long>(n);
            if (errno != EINTR) return -1;
        }
    });
    ::close(fd);
    return out;
#else
    const std::uintmax_t dichiarata = fs::file_size(vero, ec);
    if (!ec && dichiarata > massimo) {
        out.esito = FileLetto::Esito::TroppoGrande;
        return out;
    }
    std::ifstream f(vero, std::ios::binary);
    if (!f) return out;
    return leggi_al_massimo(massimo, [&f](char* dove, std::size_t quanti) -> long long {
        f.read(dove, static_cast<std::streamsize>(quanti));
        if (f.bad()) return -1;
        return static_cast<long long>(f.gcount());
    });
#endif
}

}  // namespace

FileLetto leggi_dal_disco(const std::filesystem::path& cartella, const std::string& nome, std::uintmax_t massimo) {
    namespace fs = std::filesystem;
    FileLetto out;
    const fs::path percorso = cartella / nome;
    std::error_code ec;
    const fs::file_status proprio = fs::symlink_status(percorso, ec);
    if (ec) return out;
    fs::path vero = percorso;
    if (fs::is_symlink(proprio)) {
        // Un collegamento si segue fino in fondo; il file vero deve stare dentro la cartella del pacchetto, risolta
        // anche lei (puo' essere a sua volta un collegamento, es. una cartella sincronizzata).
        if (!fs::exists(percorso, ec)) {
            out.esito = ec ? FileLetto::Esito::Illeggibile : FileLetto::Esito::CollegamentoRotto;
            return out;
        }
        vero = fs::canonical(percorso, ec);
        if (ec) return out;
        const fs::path base = fs::canonical(cartella, ec);
        if (ec) return out;
        if (!dentro(vero, base)) {
            out.esito = FileLetto::Esito::FuoriCartella;
            return out;
        }
    }
    return leggi_file_normale(vero, massimo);
}

FileLetto leggi_file_esterno(const std::filesystem::path& file, std::uintmax_t massimo) {
    namespace fs = std::filesystem;
    FileLetto out;
    std::error_code ec;
    const fs::file_status proprio = fs::symlink_status(file, ec);
    if (ec) return out;
    fs::path vero = file;
    if (fs::is_symlink(proprio)) {
        // Un collegamento si segue fino in fondo: deve portare a un file normale (qui senza il vincolo della cartella, perche'
        // il file lo nomina l'utente e non arriva dentro un pacchetto preparato da altri).
        if (!fs::exists(file, ec)) {
            out.esito = ec ? FileLetto::Esito::Illeggibile : FileLetto::Esito::CollegamentoRotto;
            return out;
        }
        vero = fs::canonical(file, ec);
        if (ec) return out;
    }
    return leggi_file_normale(vero, massimo);
}

FileLetto CartellaSuDisco::leggi(const std::string& nome, std::uintmax_t massimo) const {
    return leggi_dal_disco(cartella_, nome, massimo);
}

std::vector<Sorgente::Voce> PacchettoIncorporato::voci() const {
    std::vector<Voce> v;
    const std::string prefisso = cartella_ + "/";
    for (const auto& r : risorse::elenco()) {
        const std::string nome = r.nome;
        if (nome.rfind(prefisso, 0) == 0 && nome.find('/', prefisso.size()) == std::string::npos)
            v.push_back({nome.substr(prefisso.size()), false});
    }
    return v;
}

FileLetto PacchettoIncorporato::leggi(const std::string& nome, std::uintmax_t massimo) const {
    FileLetto out;
    const auto testo = risorse::trova(cartella_ + "/" + nome);
    if (!testo) return out;
    if (testo->size() > massimo) {
        out.esito = FileLetto::Esito::TroppoGrande;
        return out;
    }
    out.esito = FileLetto::Esito::Letto;
    out.testo = std::string(*testo);
    return out;
}

std::vector<Sorgente::Voce> PacchettoInMemoria::voci() const {
    std::vector<Voce> v;
    for (const auto& [nome, testo] : file) v.push_back({nome, false});
    return v;
}

FileLetto PacchettoInMemoria::leggi(const std::string& nome, std::uintmax_t massimo) const {
    FileLetto out;
    const auto it = file.find(nome);
    if (it == file.end()) return out;
    if (it->second.size() > massimo) {
        out.esito = FileLetto::Esito::TroppoGrande;
        return out;
    }
    out.esito = FileLetto::Esito::Letto;
    out.testo = it->second;
    return out;
}

bool Lettura::forma_valida() const {
    // Gli avvisi (es. un file non riconosciuto, dati in chiaro) non fermano i controlli sul contenuto.
    return std::all_of(problemi.begin(), problemi.end(),
                       [](const Problem& p) { return definizione_controllo(p.check).livello == Livello::Avviso; });
}

namespace {

// --- JSON senza chiavi ripetute ----------------------------------------------------------------------

std::string escape(const std::string& chiave) {
    std::string s;
    for (char c : chiave) s += c == '~' ? "~0" : c == '/' ? "~1" : std::string(1, c);
    return s;
}

struct Analisi {
    std::optional<JsonDati> documento;
    std::vector<std::string> chiavi_ripetute;   // percorsi JSON delle chiavi ripetute
    int riga = 0, colonna = 0;                  // posizione dell'errore di sintassi
    bool numero_enorme = false;                 // un numero troppo grande anche per un numero con decimali (es. 1e400)
};

// Riga e colonna del byte "fine" del testo (colonne contate in caratteri UTF-8).
std::pair<int, int> riga_e_colonna(const std::string& testo, std::size_t fine) {
    int riga = 1, colonna = 1;
    for (std::size_t i = 0; i < fine && i < testo.size(); ++i) {
        if (testo[i] == '\n') {
            ++riga;
            colonna = 1;
        } else if ((static_cast<unsigned char>(testo[i]) & 0xC0) != 0x80) {
            ++colonna;
        }
    }
    return {riga, colonna};
}

// Il primo numero del JSON (fuori dai testi tra virgolette) che non sta in un numero con decimali, es. 1e400: la
// libreria JSON lo rifiuta senza dire dove. Restituisce la sua posizione nel testo, o la fine se non c'e'.
std::size_t numero_enorme(const std::string& t) {
    bool in_testo = false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const char c = t[i];
        if (in_testo) {
            if (c == '\\') ++i;
            else if (c == '"') in_testo = false;
            continue;
        }
        if (c == '"') {
            in_testo = true;
            continue;
        }
        if (c != '-' && (c < '0' || c > '9')) continue;
        std::size_t fine = i + 1;
        while (fine < t.size() && std::string_view("0123456789+-.eE").find(t[fine]) != std::string_view::npos) ++fine;
        double valore = 0.0;
        const char* inizio = t.data() + i + (c == '-' ? 1 : 0);
        const auto [p, errore] = std::from_chars(inizio, t.data() + fine, valore);
        const std::string_view numero(t.data() + i, fine - i);
        // Fuori misura per eccesso, non per difetto (1e-400 la libreria lo legge come zero).
        if (errore == std::errc::result_out_of_range && numero.find("e-") == std::string_view::npos &&
            numero.find("E-") == std::string_view::npos)
            return i;
        i = fine - 1;
    }
    return t.size();
}

// nlohmann/json tiene in silenzio l'ultimo valore di una chiave ripetuta: qui la si trova e la si segnala.
Analisi analizza(const std::string& testo) {
    struct Livello {
        bool oggetto = false;
        std::set<std::string> chiavi;
        std::string chiave;
        long indice = -1;
    };
    std::vector<Livello> pila;
    Analisi a;
    const auto percorso = [&pila]() {
        std::string p;
        for (const Livello& l : pila) p += "/" + (l.oggetto ? escape(l.chiave) : std::to_string(l.indice));
        return p;
    };
    const auto nuovo_valore = [&pila]() {
        if (!pila.empty() && !pila.back().oggetto) ++pila.back().indice;
    };
    const JsonDati::parser_callback_t richiamo = [&](int, JsonDati::parse_event_t evento, JsonDati& valore) {
        switch (evento) {
            case JsonDati::parse_event_t::object_start:
            case JsonDati::parse_event_t::array_start:
                nuovo_valore();
                pila.push_back({evento == JsonDati::parse_event_t::object_start, {}, {}, -1});
                break;
            case JsonDati::parse_event_t::object_end:
            case JsonDati::parse_event_t::array_end:
                if (!pila.empty()) pila.pop_back();
                break;
            case JsonDati::parse_event_t::key: {
                const std::string chiave = valore.get<std::string>();
                pila.back().chiave = chiave;
                if (!pila.back().chiavi.insert(chiave).second) a.chiavi_ripetute.push_back(percorso());
                break;
            }
            case JsonDati::parse_event_t::value:
                nuovo_valore();
                break;
        }
        return true;
    };
    try {
        a.documento = JsonDati::parse(testo, richiamo);
    } catch (const JsonDati::parse_error& e) {
        a.documento.reset();
        std::tie(a.riga, a.colonna) = riga_e_colonna(testo, e.byte > 0 ? e.byte - 1 : 0);
    } catch (const JsonDati::out_of_range&) {
        // Un numero troppo grande (es. 1e400): un errore nei dati, non un guasto del programma (trovato dal fuzzing).
        a.documento.reset();
        a.numero_enorme = true;
        std::tie(a.riga, a.colonna) = riga_e_colonna(testo, numero_enorme(testo));
    } catch (const JsonDati::exception&) {
        // Qualunque altro rifiuto della libreria JSON: il file non si usa (nessun caso noto).
        a.documento.reset();
        a.riga = 1;
        a.colonna = 1;
    }
    return a;
}

// --- Codifica: il JSON e' sempre UTF-8 (RFC 8259) -----------------------------------------------------

struct CodificaSbagliata {
    bool utf16 = false;     // file salvato in UTF-16 (il "Unicode" del Blocco note)
    int riga = 0, colonna = 0;   // primo carattere non UTF-8 (solo se non e' UTF-16)
};

// Lunghezza della sequenza UTF-8 valida che comincia in t[i], oppure 0.
std::size_t sequenza_utf8(const std::string& t, std::size_t i) {
    const auto b = [&](std::size_t k) { return static_cast<unsigned char>(t[k]); };
    const unsigned char c = b(i);
    if (c < 0x80) return 1;
    std::size_t n = 0;
    unsigned cp = 0, minimo = 0;
    if ((c & 0xE0) == 0xC0) { n = 2; cp = c & 0x1Fu; minimo = 0x80; }
    else if ((c & 0xF0) == 0xE0) { n = 3; cp = c & 0x0Fu; minimo = 0x800; }
    else if ((c & 0xF8) == 0xF0) { n = 4; cp = c & 0x07u; minimo = 0x10000; }
    else return 0;
    if (i + n > t.size()) return 0;
    for (std::size_t k = 1; k < n; ++k) {
        if ((b(i + k) & 0xC0) != 0x80) return 0;
        cp = (cp << 6) | (b(i + k) & 0x3Fu);
    }
    if (cp < minimo || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
    return n;
}

// Il testo non e' UTF-8? Il controllo viene prima della lettura del JSON: un carattere in un'altra codifica
// (es. un file salvato come "ANSI") farebbe pensare a una virgola mancante.
std::optional<CodificaSbagliata> codifica_sbagliata(const std::string& t) {
    const auto b = [&](std::size_t k) { return static_cast<unsigned char>(t[k]); };
    if (t.size() >= 2 && ((b(0) == 0xFF && b(1) == 0xFE) || (b(0) == 0xFE && b(1) == 0xFF) || b(0) == 0 || b(1) == 0))
        return CodificaSbagliata{true, 0, 0};
    int riga = 1, colonna = 1;
    for (std::size_t i = 0; i < t.size();) {
        const std::size_t n = sequenza_utf8(t, i);
        if (n == 0) return CodificaSbagliata{false, riga, colonna};
        if (t[i] == '\n') {
            ++riga;
            colonna = 1;
        } else {
            ++colonna;
        }
        i += n;
    }
    return std::nullopt;
}

// --- Dal JSON (gia' conforme allo schema) al modello --------------------------------------------------

class Conversione {
public:
    explicit Conversione(std::string file) : file_(std::move(file)) {}

    Source src(const std::string& p) const { return Source{file_, p, 0, 0}; }
    Ref ref(const JsonDati& o, const char* k, const std::string& p) const {
        return Ref{o.at(k).get<std::string>(), src(p + "/" + k)};
    }
    std::optional<Ref> ref_opz(const JsonDati& o, const char* k, const std::string& p) const {
        if (!o.contains(k)) return std::nullopt;
        return ref(o, k, p);
    }

    static std::string testo(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        return it == o.end() ? std::string() : it->get<std::string>();
    }
    static std::optional<int> intero(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        return it->get<int>();
    }
    static std::optional<double> decimale(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        return it->get<double>();
    }
    static bool vero(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        return it != o.end() && it->get<bool>();
    }
    static Day data(const JsonDati& v) {
        const auto d = day_from_text(v.get<std::string>());
        if (!d) throw std::logic_error("data non valida dopo il controllo dello schema");   // senza il valore: e' un dato
        return *d;
    }
    static std::optional<Day> data_opz(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        return data(*it);
    }
    static Minutes orario(const JsonDati& v) {
        const auto m = minutes_from_text(v.get<std::string>());
        if (!m) throw std::logic_error("orario non valido dopo il controllo dello schema");
        return *m;
    }
    static std::optional<Minutes> orario_opz(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        return orario(*it);
    }
    static const JsonDati& elenco(const JsonDati& o, const char* k) {
        static const JsonDati vuoto = JsonDati::array();
        const auto it = o.find(k);
        return it == o.end() ? vuoto : *it;
    }
    static Coord coordinate(const JsonDati& c) { return Coord{c.at("lat").get<double>(), c.at("lon").get<double>()}; }
    static std::optional<Coord> coordinate_opz(const JsonDati& o, const char* k) {
        const auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        return coordinate(*it);
    }
    static std::vector<ExternalCode> esterni(const JsonDati& o) {
        std::vector<ExternalCode> v;
        for (const auto& e : elenco(o, "codici_esterni"))
            v.push_back({e.at("sistema").get<std::string>(), e.at("tipo").get<std::string>(), e.at("codice").get<std::string>()});
        return v;
    }
    static std::vector<std::string> testi(const JsonDati& o, const char* k) {
        std::vector<std::string> v;
        for (const auto& t : elenco(o, k)) v.push_back(t.get<std::string>());
        return v;
    }
    static Weekdays giorni(const JsonDati& elenco_giorni) {
        static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
        Weekdays w;
        for (const auto& g : elenco_giorni)
            for (int i = 0; i < 7; ++i)
                if (g.get<std::string>() == nomi[i]) w.add(static_cast<Weekday>(i));
        return w;
    }

private:
    std::string file_;
};

std::string indice(const std::string& base, std::size_t i) { return base + "/" + std::to_string(i); }

// Valori degli elenchi fissi del formato.
template <class E>
E valore_di(const std::vector<std::pair<const char*, E>>& tabella, const std::string& testo) {
    for (const auto& [nome, e] : tabella)
        if (testo == nome) return e;
    throw std::logic_error("valore di un elenco fisso non previsto dallo schema");
}

const std::vector<std::pair<const char*, Grade>> kGradi = {
    {"infanzia", Grade::Kindergarten}, {"primaria", Grade::Primary},
    {"secondaria_primo_grado", Grade::LowerSecondary}, {"secondaria_secondo_grado", Grade::UpperSecondary}};
const std::vector<std::pair<const char*, GroupType>> kTipiGruppo = {
    {"studenti", GroupType::Students}, {"disabili", GroupType::Disabled}, {"utenti_linea", GroupType::LineUsers},
    {"adulti_autorizzati", GroupType::AuthorizedAdults}, {"altro", GroupType::Other}};
const std::vector<std::pair<const char*, Need>> kEsigenze = {
    {"carrozzina", Need::Wheelchair}, {"assistente", Need::Assistant}, {"altro", Need::Other}};
const std::vector<std::pair<const char*, ServiceKind>> kTipiServizio = {
    {"linea", ServiceKind::Line}, {"scolastico", ServiceKind::School}, {"disabili", ServiceKind::Disability},
    {"ncc", ServiceKind::Ncc}, {"altro", ServiceKind::Other}};
const std::vector<std::pair<const char*, CenterType>> kTipiCentro = {
    {"diurno", CenterType::Day}, {"terapie", CenterType::Therapy}, {"socio_educativo", CenterType::SocioEducational},
    {"altro", CenterType::Other}};
const std::vector<std::pair<const char*, VehicleCategory>> kCategorie = {
    {"M1", VehicleCategory::M1}, {"M2", VehicleCategory::M2}, {"M3", VehicleCategory::M3}};

template <class E>
std::vector<E> valori_di(const std::vector<std::pair<const char*, E>>& tabella, const JsonDati& o, const char* k) {
    std::vector<E> v;
    for (const auto& t : Conversione::elenco(o, k)) v.push_back(valore_di(tabella, t.get<std::string>()));
    return v;
}

// Fonte con il documento obbligatorio e il punto facoltativo (norme, festivita').
RuleSource fonte_documento(const JsonDati& f) {
    return RuleSource{f.at("documento").get<std::string>(), Conversione::testo(f, "punto"), Conversione::testo(f, "riferimenti")};
}

std::vector<Ref> riferimenti(const JsonDati& o, const char* k, const std::string& p, const Conversione& c) {
    std::vector<Ref> v;
    const auto& e = Conversione::elenco(o, k);
    for (std::size_t i = 0; i < e.size(); ++i) v.push_back({e[i].get<std::string>(), c.src(indice(p + "/" + k, i))});
    return v;
}

// --- Orari di lavoro (K-011) -------------------------------------------------------------------------

TimeCategory categoria_tempo(const JsonDati& v) {
    return valore_di<TimeCategory>({{"guida", TimeCategory::Driving}, {"altre_mansioni", TimeCategory::OtherWork},
                                    {"disponibilita", TimeCategory::Availability}, {"reperibilita", TimeCategory::OnCall},
                                    {"interruzione", TimeCategory::Break}},
                                   v.get<std::string>());
}

std::vector<TimeCategory> categorie_tempo(const JsonDati& o, const char* k) {
    std::vector<TimeCategory> v;
    for (const auto& x : Conversione::elenco(o, k)) v.push_back(categoria_tempo(x));
    return v;
}

const std::vector<std::pair<const char*, RuleFamily>> kFamiglie = {
    {"guida", RuleFamily::Driving}, {"riposi", RuleFamily::Rest}, {"lavoro", RuleFamily::Work}, {"notturno", RuleFamily::Night},
    {"giornate", RuleFamily::Days}};
const std::vector<std::pair<const char*, RuleType>> kTipiRegola = {
    {"conteggio_lavoro", RuleType::WorkCount},          {"lavoro_massimo", RuleType::MaxWork},
    {"guida_continua", RuleType::ContinuousDriving},    {"guida_massima", RuleType::MaxDriving},
    {"lavoro_continuo", RuleType::ContinuousWork},      {"riposo_giornaliero", RuleType::DailyRest},
    {"riposo_settimanale", RuleType::WeeklyRest},       {"lavoro_notturno", RuleType::NightWork},
    {"giornate_massime", RuleType::MaxDays},            {"ampiezza_massima", RuleType::MaxSpan},
    {"giorni_consecutivi", RuleType::ConsecutiveDays}};
const std::vector<std::pair<const char*, RulePeriod>> kPeriodi = {
    {"giornata", RulePeriod::Workday}, {"24_ore", RulePeriod::Day24},          {"settimana", RulePeriod::Week},
    {"due_settimane", RulePeriod::TwoWeeks}, {"mese", RulePeriod::Month}, {"tra_due_riposi", RulePeriod::BetweenRests}};
const std::vector<std::pair<const char*, EmploymentKind>> kRapporti = {
    {"titolare", EmploymentKind::Owner}, {"collaboratore_familiare", EmploymentKind::FamilyHelper}, {"socio", EmploymentKind::Partner},
    {"dipendente_tempo_pieno", EmploymentKind::FullTime}, {"dipendente_part_time", EmploymentKind::PartTime},
    {"a_chiamata", EmploymentKind::OnCall}, {"tempo_determinato", EmploymentKind::FixedTerm}, {"stagionale", EmploymentKind::Seasonal},
    {"autonomo", EmploymentKind::SelfEmployed}, {"volontario", EmploymentKind::Volunteer}, {"altro", EmploymentKind::Other}};
const std::vector<std::pair<const char*, ShiftRole>> kRuoliTurno = {
    {"autista", ShiftRole::Driver}, {"secondo_autista", ShiftRole::SecondDriver}, {"assistente", ShiftRole::Escort}};

// Una condizione del regime con i valori certi e quelli da confermare; tabella = l'elenco fisso dei valori (nullptr: testi).
template <class T>
Applies<T> condizione_regime(const JsonDati& o, const char* k, const std::vector<std::pair<const char*, T>>* tabella) {
    Applies<T> a;
    const auto it = o.find(k);
    if (it == o.end()) return a;
    a.present = true;
    for (const auto& [campo, out] : {std::pair<const char*, std::vector<T>*>{"certi", &a.certain}, {"da_confermare", &a.to_confirm}})
        for (const auto& v : Conversione::elenco(*it, campo)) {
            if constexpr (std::is_same_v<T, std::string>) out->push_back(v.template get<std::string>());
            else out->push_back(valore_di(*tabella, v.template get<std::string>()));
        }
    return a;
}

// I parametri di una lettura di una regola. Il campo "categorie" vale per il conteggio, "interrompono" per la guida continua.
RuleParams parametri_regola(const JsonDati& o, RuleType tipo) {
    using C = Conversione;
    RuleParams r;
    r.measure_name = C::testo(o, "nome_misura");
    r.categories = categorie_tempo(o, tipo == RuleType::ContinuousDriving ? "interrompono" : "categorie");
    r.stops_up_to = C::intero(o, "soste_fino_a_minuti");
    const auto quota = [&](const char* k) -> std::optional<IdleShare> {
        if (!o.contains(k)) return std::nullopt;
        return IdleShare{categorie_tempo(o.at(k), "categorie"), o.at(k).at("percento").get<int>()};
    };
    r.idle_away = quota("inoperoso_fuori_residenza");
    r.idle_home = quota("inoperoso_in_residenza");
    r.max_minutes = C::intero(o, "massimo_minuti");
    r.normal_minutes = C::intero(o, "normale_minuti");
    if (const auto it = o.find("media"); it != o.end()) {
        r.average_weeks = C::intero(*it, "settimane");
        r.average_months = C::intero(*it, "mesi");
        r.average_days = C::intero(*it, "giorni");
    }
    if (const auto it = o.find("estensione"); it != o.end()) {
        r.extension_max = it->at("massimo_minuti").get<int>();
        r.extension_times = it->at("volte_a_settimana").get<int>();
    }
    for (const auto& z : C::elenco(o, "azzera_con")) {
        BreakPattern b;
        for (const auto& m : z.at("parti_minuti")) b.parts.push_back(m.get<int>());
        b.occasional_only = C::vero(z, "solo_servizi_occasionali");
        r.resets.push_back(b);
    }
    if (const auto it = o.find("interruzioni_brevi_contate"); it != o.end()) {
        r.short_counted_up_to = it->at("fino_a_minuti").get<int>();
        r.short_counted_count = it->at("quante").get<int>();
    }
    r.terminus_stops_over = C::intero(o, "eccezione_soste_capolinea_oltre_minuti");
    r.fraction_min = C::intero(o, "frazione_minima_minuti");
    for (const auto& z : C::elenco(o, "pause")) r.pauses.push_back({z.at("lavoro_oltre_minuti").get<int>(), z.at("pausa_minuti").get<int>()});
    r.min_minutes = C::intero(o, "minimo_minuti");
    if (const auto it = o.find("frazionato"); it != o.end())
        for (const auto& m : it->at("parti_minuti")) r.split.push_back(m.get<int>());
    if (const auto it = o.find("ridotto"); it != o.end()) {
        r.reduced_min = it->at("minimo_minuti").get<int>();
        r.reduced_times = C::intero(*it, "volte");
    }
    if (const auto it = o.find("media_riposo"); it != o.end()) {
        r.rest_average_min = it->at("minimo_minuti").get<int>();
        r.rest_average_days = it->at("giorni").get<int>();
        r.rest_average_exclude_from = C::intero(*it, "esclusi_riposi_di_almeno_minuti");
        for (const auto& z : C::elenco(*it, "salvo_interruzioni")) r.rest_average_except.push_back({z.at("minuti").get<int>(), z.at("quante").get<int>()});
    }
    if (const auto it = o.find("reperibilita_interrompe"); it != o.end()) r.on_call_interrupts = it->get<bool>();
    r.two_weeks_regular = C::intero(o, "regolari_in_due_settimane");
    r.within_24h_periods = C::intero(o, "entro_periodi_di_24_ore");
    r.cumulation_weeks = C::intero(o, "cumulo_settimane");
    if (const auto it = o.find("compensazione"); it != o.end()) {
        r.compensation_weeks = it->at("entro_settimane").get<int>();
        r.compensation_attached = it->at("attaccata_a_riposo_minuti").get<int>();
    }
    if (const auto it = o.find("fascia"); it != o.end()) {
        r.band_from = C::orario(it->at("dalle"));
        r.band_to = C::orario(it->at("alle"));
    }
    r.max_days = C::intero(o, tipo == RuleType::ConsecutiveDays ? "massimo_giorni" : "massimo_giornate");
    r.years = C::intero(o, "anni");
    return r;
}

WorkRule regola_orari(const JsonDati& o, const std::string& p, const Conversione& c) {
    WorkRule w;
    w.code = o.at("codice").get<std::string>();
    w.type = valore_di(kTipiRegola, o.at("tipo").get<std::string>());
    w.family = valore_di(kFamiglie, o.at("famiglia").get<std::string>());
    if (o.contains("periodo")) w.period = valore_di(kPeriodi, o.at("periodo").get<std::string>());
    if (o.contains("misura"))
        w.measure = valore_di<RestMeasure>({{"24_ore_dall_inizio_della_giornata", RestMeasure::From24hStart},
                                            {"24_ore_dalla_fine_del_riposo", RestMeasure::From24hEndRest},
                                            {"tra_due_giornate", RestMeasure::BetweenWorkdays}},
                                           o.at("misura").get<std::string>());
    w.certain = parametri_regola(o, w.type);
    // La lettura prudente: gli stessi campi della regola, con quelli scritti in "prudente" al loro posto.
    if (const auto it = o.find("prudente"); it != o.end()) {
        JsonDati unita = o;
        unita.erase("prudente");
        for (const auto& [k, v] : it->items())
            if (k != "nota") unita[k] = v;
        w.prudent = parametri_regola(unita, w.type);
        w.prudent_note = c.testo(*it, "nota");
    }
    if (const auto it = o.find("straordinario"); it != o.end())
        w.overtime = Overtime{it->at("denuncia").get<std::string>(), it->at("ricorrente").get<std::string>(), c.vero(*it, "ricorrente_da_confermare")};
    w.source = fonte_documento(o.at("fonte"));
    w.to_confirm = c.vero(o, "da_confermare");
    w.note = c.testo(o, "nota");
    w.src = c.src(p);
    return w;
}

Regime regime(const JsonDati& o, const std::string& p, const Conversione& c) {
    Regime r;
    r.code = o.at("codice").get<std::string>();
    r.name = o.at("nome").get<std::string>();
    r.kind = o.at("tipo").get<std::string>() == "legge" ? RegimeKind::Law : RegimeKind::CollectiveAgreement;
    r.source = fonte_documento(o.at("fonte"));
    r.valid_from = c.data_opz(o, "valido_dal");
    r.valid_to = c.data_opz(o, "valido_al");
    r.to_confirm = c.vero(o, "da_confermare");
    r.note = c.testo(o, "nota");
    if (const auto it = o.find("si_applica"); it != o.end()) {
        const JsonDati& a = *it;
        r.roles = condizione_regime(a, "ruoli", &kRuoliTurno);
        r.employments = condizione_regime(a, "rapporti", &kRapporti);
        r.agreements = condizione_regime<std::string>(a, "contratti_collettivi", nullptr);
        r.service_kinds = condizione_regime(a, "tipi_servizio", &kTipiServizio);
        if (const auto m = a.find("mezzi"); m != a.end())
            r.vehicle = VehicleCondition{m->at("persone_trasportabili_oltre").get<int>(), c.vero(*m, "da_confermare")};
        if (const auto m = a.find("percorso"); m != a.end())
            r.route = RouteCondition{c.decimale(*m, "fino_a_km"), c.decimale(*m, "oltre_km"), c.vero(*m, "da_confermare")};
        r.like = c.ref_opz(a, "come_regime", p + "/si_applica");
        if (const auto e = a.find("estensione_come_regime"); e != a.end()) r.like_extension_to_confirm = e->get<std::string>() != "vale";
    }
    const auto& escl = c.elenco(o, "esclusioni");
    for (std::size_t k = 0; k < escl.size(); ++k) {
        RegimeExclusion e;
        e.kinds = valori_di(kTipiServizio, escl[k], "tipi_servizio");
        e.together_with = valori_di(kTipiServizio, escl[k], "insieme_a");   // K-011 aggiunta 1
        e.route_up_to_km = c.decimale(escl[k], "percorso_fino_a_km");
        e.to_confirm = c.vero(escl[k], "da_confermare");
        if (escl[k].contains("fonte")) e.source = fonte_documento(escl[k].at("fonte"));
        e.note = c.testo(escl[k], "nota");
        e.src = c.src(indice(p + "/esclusioni", k));
        r.exclusions.push_back(e);
    }
    if (const auto it = o.find("guida_delle_corse_escluse"); it != o.end()) {   // K-011 aggiunta 1
        ExcludedDriving g;
        g.certain = categoria_tempo(it->at("conta_come"));
        g.prudent = it->contains("prudente") ? categoria_tempo(it->at("prudente")) : g.certain;
        g.source = fonte_documento(it->at("fonte"));
        g.note = c.testo(*it, "nota");
        g.src = c.src(p + "/guida_delle_corse_escluse");
        r.excluded_driving = g;
    }
    if (const auto it = o.find("servizi_occasionali"); it != o.end()) {
        if (it->at("tipi_servizio").is_array()) {
            // Versione 2: un solo "da confermare" per tutto l'elenco.
            r.occasional.present = true;
            (c.vero(*it, "da_confermare") ? r.occasional.to_confirm : r.occasional.certain) =
                valori_di(kTipiServizio, *it, "tipi_servizio");
        } else {
            // Versione 3 (K-012): tipo per tipo, certi o da confermare, con la fonte.
            r.occasional = condizione_regime(*it, "tipi_servizio", &kTipiServizio);
            if (it->contains("fonte")) r.occasional_source = fonte_documento(it->at("fonte"));
            r.occasional_note = c.testo(*it, "nota");
        }
    }
    if (const auto it = o.find("estensione"); it != o.end()) {
        r.week_extension = true;
        r.extension_families = valori_di(kFamiglie, *it, "famiglie");
    }
    const auto& esc = c.elenco(o, "esclude");
    for (std::size_t k = 0; k < esc.size(); ++k) {
        const std::string pe = indice(p + "/esclude", k);
        r.overrides.push_back({c.ref(esc[k], "regime", pe), valori_di(kFamiglie, esc[k], "famiglie"),
                               esc[k].at("effetto").get<std::string>() == "esclude" ? ExclusionEffect::Exclude : ExclusionEffect::ToConfirm,
                               c.src(pe)});
    }
    const auto& casi = c.elenco(o, "casi_non_trattati");
    for (std::size_t k = 0; k < casi.size(); ++k)
        r.untreated.push_back({UntreatedCase::MultiManning, fonte_documento(casi[k].at("fonte")), c.testo(casi[k], "nota"),
                               c.src(indice(p + "/casi_non_trattati", k))});
    const auto& regole = c.elenco(o, "regole");
    for (std::size_t k = 0; k < regole.size(); ++k) r.rules.push_back(regola_orari(regole[k], indice(p + "/regole", k), c));
    r.src = c.src(p);
    return r;
}

ChoiceStrength forza(const JsonDati& v) { return v.get<std::string>() == "limite" ? ChoiceStrength::Limit : ChoiceStrength::Preference; }

std::vector<WorkChoice> scelte_orari(const JsonDati& o, const std::string& p, const Conversione& c) {
    std::vector<WorkChoice> out;
    const auto& e = c.elenco(o, "scelte_orari");
    for (std::size_t k = 0; k < e.size(); ++k) {
        WorkChoice w;
        w.type = valore_di(kTipiRegola, e[k].at("tipo").get<std::string>());
        if (e[k].contains("periodo")) w.period = valore_di(kPeriodi, e[k].at("periodo").get<std::string>());
        w.value = c.intero(e[k], w.type == RuleType::DailyRest         ? "minimo_minuti"
                                 : w.type == RuleType::ConsecutiveDays ? "massimo_giorni"
                                                                       : "massimo_minuti")
                      .value_or(0);
        w.strength = forza(e[k].at("forza"));
        w.note = c.testo(e[k], "nota");
        w.src = c.src(indice(p + "/scelte_orari", k));
        out.push_back(w);
    }
    return out;
}

// Modo delle corse (K-011 aggiunta 1): OUT o tachigrafo per tipo di servizio, per servizio e per corsa, con la forzatura e la
// dichiarazione.
TripModes modo_corse(const JsonDati& o, const std::string& p, const Conversione& c) {
    TripModes m;
    m.regime = c.ref(o, "regime", p);
    if (o.contains("tipi_diversi"))
        m.mixed = valore_di<MixedModes>({{"piu_prudente", MixedModes::MostPrudent}, {"out", MixedModes::Out}, {"tachigrafo", MixedModes::Tachograph}},
                                        o.at("tipi_diversi").get<std::string>());
    if (o.contains("forza")) m.strength = forza(o.at("forza"));
    m.note = c.testo(o, "nota");
    m.src = c.src(p);
    // Motivo e chi sono dati personali (nella dichiarazione, dato particolare, anche legati): chi non li riceve dalla
    // cassaforte li ha mancanti, e si mostrano come "riservato" (K-011 aggiunta 2).
    const auto giustificazione = [&](const JsonDati& g, const std::string& pg) {
        ModeJustification j;
        j.reason = c.testo(g, "motivo");
        j.who = c.testo(g, "chi");
        j.when = c.data(g.at("quando"));
        j.until = c.data_opz(g, "fino_al");
        j.src = c.src(pg);
        return j;
    };
    const auto voci = [&](const char* campo, std::vector<ModeEntry>& out) {
        const auto& e = c.elenco(o, campo);
        for (std::size_t k = 0; k < e.size(); ++k) {
            const std::string pe = indice(p + "/" + campo, k);
            ModeEntry x;
            x.mode = e[k].at("modo").get<std::string>() == "tachigrafo" ? TripModeKind::Tachograph : TripModeKind::Out;
            if (e[k].contains("tipo_servizio")) x.kind = valore_di(kTipiServizio, e[k].at("tipo_servizio").get<std::string>());
            x.service = c.ref_opz(e[k], "servizio", pe);
            x.trip = c.ref_opz(e[k], "corsa", pe);
            if (e[k].contains("forza")) x.strength = forza(e[k].at("forza"));
            if (e[k].contains("forzatura")) x.forcing = giustificazione(e[k].at("forzatura"), pe + "/forzatura");
            if (e[k].contains("dichiarazione")) x.declaration = giustificazione(e[k].at("dichiarazione"), pe + "/dichiarazione");
            x.note = c.testo(e[k], "nota");
            x.src = c.src(pe);
            out.push_back(x);
        }
    };
    voci("per_tipo_servizio", m.by_kind);
    voci("servizi", m.by_service);
    voci("corse", m.by_trip);
    return m;
}

ReturnKey rientro(const JsonDati& o, Source src) {
    ReturnKey k;
    k.min_stop = Conversione::intero(o, "fermo_minimo_minuti");
    k.driving_factor = Conversione::decimale(o, "fattore_guida");
    k.max_empty_km = Conversione::decimale(o, "km_vuoti_massimi");
    if (o.contains("forza")) k.strength = forza(o.at("forza"));
    k.src = std::move(src);
    return k;
}

// --- File per file -----------------------------------------------------------------------------------

void manifesto(const JsonDati& d, Package& pk) {
    const Conversione c("pacchetto.json");
    Manifest& m = pk.manifest;
    m.code = d.at("codice").get<std::string>();
    m.name = c.testo(d, "nome");
    m.invented = c.vero(d, "dati_inventati");
    const auto& aziende = d.at("aziende");
    for (std::size_t i = 0; i < aziende.size(); ++i)
        m.companies.push_back({aziende[i].at("codice").get<std::string>(), aziende[i].at("nome").get<std::string>(),
                               c.src(indice("/aziende", i))});
    m.period = {c.data(d.at("periodo").at("dal")), c.data(d.at("periodo").at("al"))};
    const auto& origine = d.at("origine");
    m.origin = valore_di<Origin>({{"rilevato_a_mano", Origin::Manual}, {"calcolato", Origin::Computed},
                                  {"importato", Origin::Imported}, {"scenario", Origin::Scenario}},
                                 origine.at("tipo").get<std::string>());
    m.derived_from = c.testo(origine, "deriva_da");
    m.origin_note = c.testo(origine, "nota");
    m.level = d.at("livello").get<std::string>() == "completo" ? Level::Full : Level::NumbersOnly;
    m.timezone = d.at("fuso_orario").get<std::string>();
    m.currency = d.at("valuta").get<std::string>();
    m.transfer_margin_min = d.at("impostazioni").at("margine_trasbordo_minuti").get<int>();
    m.door_to_door_sensitive = c.vero(d.at("impostazioni"), "porta_a_porta_sensibile");   // versione 2
    if (const auto v = d.find("cassaforte"); v != d.end() && v->is_object()) {               // versione 2
        m.vault_id = v->at("id").get<std::string>();
        m.vault_generation = v->at("generazione").get<int>();
    }
    const auto& falsi = c.elenco(d, "falsi_allarmi");                                       // versione 3 (K-018)
    for (std::size_t i = 0; i < falsi.size(); ++i) {
        const auto& f = falsi[i];
        FalseAlarm x;
        x.check = f.at("controllo").get<std::string>();
        x.file = f.at("file").get<std::string>();
        x.field = f.at("campo").get<std::string>();
        x.element = c.testo(f, "elemento");
        x.text = f.at("testo").get<std::string>();
        x.reason = f.at("motivo").get<std::string>();
        x.when = c.data(f.at("quando"));
        x.src = c.src(indice("/falsi_allarmi", i));
        m.false_alarms.push_back(x);
    }
    m.src = c.src("");
}

// La causa di un divieto o di una misura massima (luoghi.json versione 4, K-044); nessun valore se non e' scritta.
std::optional<AccessCause> causa(const JsonDati& l, const char* campo) {
    if (!l.contains(campo)) return std::nullopt;
    return valore_di<AccessCause>({{"strada_stretta", AccessCause::NarrowRoad},
                                   {"curva_stretta", AccessCause::TightBend},
                                   {"niente_spazio_per_girarsi", AccessCause::NoTurningSpace},
                                   {"limite_di_peso", AccessCause::WeightLimit},
                                   {"altezza_limitata", AccessCause::LowHeight},
                                   {"strada_sterrata_o_ripida", AccessCause::UnpavedOrSteep},
                                   {"strada_dissestata", AccessCause::BadRoad},
                                   {"altro", AccessCause::Other}},
                                  l.at(campo).get<std::string>());
}

AccessLimits limiti(const JsonDati& l, const std::string& p, const Conversione& c) {
    AccessLimits a;
    a.max_length_m = c.decimale(l, "lunghezza_massima_m");
    a.max_width_m = c.decimale(l, "larghezza_massima_m");
    a.max_height_m = c.decimale(l, "altezza_massima_m");
    a.max_mass_t = c.decimale(l, "massa_massima_t");
    a.length_cause = causa(l, "lunghezza_massima_causa");   // luoghi.json versione 4 (K-044)
    a.width_cause = causa(l, "larghezza_massima_causa");
    a.height_cause = causa(l, "altezza_massima_causa");
    a.mass_cause = causa(l, "massa_massima_causa");
    const auto& divieti = c.elenco(l, "divieti");
    for (std::size_t k = 0; k < divieti.size(); ++k) {
        const std::string pd = indice(p + "/divieti", k);
        AccessBan b;
        b.vehicle = c.ref_opz(divieti[k], "mezzo", pd);
        if (divieti[k].contains("categoria")) b.category = valore_di(kCategorie, divieti[k].at("categoria").get<std::string>());
        b.reason = valore_di<BanReason>({{"cartello", BanReason::Sign}, {"esperienza", BanReason::Experience}, {"altro", BanReason::Other}},
                                        divieti[k].at("motivo").get<std::string>());
        b.cause = causa(divieti[k], "causa");
        b.note = c.testo(divieti[k], "nota");
        b.src = c.src(pd);
        a.bans.push_back(b);
    }
    return a;
}

// I limiti di un luogo, pubblico o privato: quelli che valgono sempre e quelli a periodo (luoghi.json versione 4, K-044).
void limiti_del_luogo(const JsonDati& l, const std::string& p, const Conversione& c, Place& x) {
    if (l.contains("limiti_accesso")) x.limits = limiti(l.at("limiti_accesso"), p + "/limiti_accesso", c);
    const auto giorno = [](const JsonDati& g) { return YearDay{g.at("mese").get<int>(), g.at("giorno").get<int>()}; };
    const auto& blocchi = c.elenco(l, "limiti_a_periodo");
    for (std::size_t i = 0; i < blocchi.size(); ++i) {
        const std::string pb = indice(p + "/limiti_a_periodo", i);
        PeriodLimits b;
        b.limits = limiti(blocchi[i], pb, c);
        const auto& periodi = blocchi[i].at("periodi");
        for (std::size_t k = 0; k < periodi.size(); ++k) {
            AccessPeriod r;
            r.yearly = periodi[k].contains("ogni_anno_dal");
            if (r.yearly) {
                r.yearly_from = giorno(periodi[k].at("ogni_anno_dal"));
                r.yearly_to = giorno(periodi[k].at("ogni_anno_al"));
            } else {
                r.from = c.data(periodi[k].at("dal"));
                r.to = c.data(periodi[k].at("al"));
            }
            r.src = c.src(indice(pb + "/periodi", k));
            b.periods.push_back(r);
        }
        b.src = c.src(pb);
        x.period_limits.push_back(b);
    }
}

CancelledChoices scelte_annullate(const JsonDati& o);   // K-048, con le linee

void aziende(const JsonDati& d, Package& pk) {
    const Conversione c("aziende.json");
    const auto& v = d.at("aziende");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& a = v[i];
        const std::string p = indice("/aziende", i);
        CompanySettings x;
        x.company = c.ref(a, "azienda", p);
        x.norms = c.ref_opz(a, "norme", p);
        const auto& imp = a.at("impostazioni");
        x.shelter = valore_di<ShelterNearHome>({{"preferito", ShelterNearHome::Preferred}, {"ammesso", ShelterNearHome::Allowed},
                                                {"mai", ShelterNearHome::Never}},
                                               imp.at("ricovero_vicino_a_casa").get<std::string>());
        x.pairing = valore_di<DriverVehiclePairing>({{"nessuno", DriverVehiclePairing::None}, {"preferito", DriverVehiclePairing::Preferred},
                                                     {"fisso", DriverVehiclePairing::Fixed}},
                                                    imp.at("abbinamento_autista_mezzo").get<std::string>());
        const auto& att = c.elenco(a, "attivita");
        for (std::size_t k = 0; k < att.size(); ++k) {
            ActivityType y;
            y.code = att[k].at("codice").get<std::string>();
            y.name = att[k].at("nome").get<std::string>();
            y.uses_vehicle = att[k].at("usa_il_mezzo").get<bool>();
            if (att[k].contains("tempo")) y.time = categoria_tempo(att[k].at("tempo"));   // versione 2
            y.note = c.testo(att[k], "nota");
            y.src = c.src(indice(p + "/attivita", k));
            y.adapts = att[k].value("si_adatta_alla_corsa", false);   // versione 9 (K-049)
            x.activities.push_back(y);
        }
        // Versione 2 (K-011): orari di lavoro.
        if (const auto it = imp.find("soste_non_scritte"); it != imp.end()) {
            UnwrittenStops u;
            u.category = categoria_tempo(it->at("categoria"));
            u.over_minutes = c.intero(*it, "oltre_minuti");
            if (it->contains("categoria_oltre")) u.category_over = categoria_tempo(it->at("categoria_oltre"));
            u.src = c.src(p + "/impostazioni/soste_non_scritte");
            x.unwritten = u;
        }
        x.days_margin = c.intero(imp, "margine_giornate_massime");
        x.choices = scelte_orari(a, p, c);
        if (a.contains("rientro")) x.return_key = rientro(a.at("rientro"), c.src(p + "/rientro"));
        if (a.contains("modo_corse")) x.trip_modes = modo_corse(a.at("modo_corse"), p + "/modo_corse", c);
        for (const auto& w : c.elenco(a, "parole_sulla_salute")) x.health_words.push_back(w.get<std::string>());   // versione 4
        const auto& fin = c.elenco(a, "finestre_centri");   // versione 5 (K-032)
        for (std::size_t k = 0; k < fin.size(); ++k) {
            const std::string pf = indice(p + "/finestre_centri", k);
            x.center_windows.push_back({c.ref(fin[k], "scuola", pf), c.intero(fin[k], "andata_minuti"), c.intero(fin[k], "ritorno_minuti"),
                                        c.intero(fin[k], "anticipo_minuti"), c.src(pf)});
        }
        x.max_transfer_wait_min = c.intero(a, "attesa_massima_trasbordo_minuti");   // versione 6 (K-041)
        x.same_place_m = c.intero(a, "stesso_posto_metri");                          // versione 7 (K-047)
        if (const auto it = a.find("corse_annullate"); it != a.end()) x.cancelled = scelte_annullate(*it);   // versione 8 (K-048)
        x.min_before_departure = c.intero(a, "minuti_prima_della_partenza");   // versione 9 (K-049)
        x.sign_days = c.intero(a, "giorni_segno_cambio");
        const auto& spec = c.elenco(a, "speciali_esigenze");
        for (std::size_t k = 0; k < spec.size(); ++k) {
            const std::string ps = indice(p + "/speciali_esigenze", k);
            x.special_needs.push_back({c.ref(spec[k], "regola", ps), spec[k].at("riferimento").get<std::string>(), c.testo(spec[k], "nota"),
                                       c.src(ps)});
        }
        const auto voci = [&](const char* campo, std::vector<ListEntry>& out) {
            const auto& e = c.elenco(a, campo);
            for (std::size_t k = 0; k < e.size(); ++k)
                out.push_back({e[k].at("codice").get<std::string>(), e[k].at("nome").get<std::string>(), c.testo(e[k], "nota"),
                               c.src(indice(p + "/" + campo, k))});
        };
        voci("tipi_assenza", x.absence_types);
        voci("tipi_fermo", x.stop_types);
        voci("competenze", x.competences);
        x.note = c.testo(a, "nota");
        x.src = c.src(p);
        pk.company_settings.push_back(x);
    }
}

void norme(const JsonDati& d, Package& pk) {
    const Conversione c("norme.json");
    const auto& v = d.at("norme");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& n = v[i];
        const std::string p = indice("/norme", i);
        Norms x;
        x.code = n.at("codice").get<std::string>();
        x.name = n.at("nome").get<std::string>();
        x.country = n.at("paese").get<std::string>();
        const auto voci = [&](const char* campo, std::vector<NormEntry>& out) {
            const auto& e = c.elenco(n, campo);
            for (std::size_t k = 0; k < e.size(); ++k) {
                NormEntry y;
                y.code = e[k].at("codice").get<std::string>();
                y.name = e[k].at("nome").get<std::string>();
                if (e[k].contains("fonte")) y.source = fonte_documento(e[k].at("fonte"));
                y.note = c.testo(e[k], "nota");
                y.src = c.src(indice(p + "/" + campo, k));
                out.push_back(y);
            }
        };
        voci("abilitazioni", x.licences);
        voci("usi", x.uses);
        const auto& req = c.elenco(n, "requisiti_guida");
        for (std::size_t k = 0; k < req.size(); ++k) {
            const auto& r = req[k];
            const std::string pr = indice(p + "/requisiti_guida", k);
            DrivingRequirement y;
            y.categories = valori_di(kCategorie, r, "categorie");
            y.min_seats = c.intero(r, "posti_da");
            y.max_seats = c.intero(r, "posti_fino_a");
            if (r.contains("rimorchio")) y.trailer = r.at("rimorchio").get<bool>();
            y.uses = riferimenti(r, "usi", pr, c);
            const auto& alt = r.at("alternative");
            for (std::size_t q = 0; q < alt.size(); ++q) {
                const std::string pa = indice(pr + "/alternative", q);
                y.alternatives.push_back({riferimenti(alt[q], "abilitazioni", pa, c), c.intero(alt[q], "posti_fino_a"),
                                          c.decimale(alt[q], "lunghezza_fino_a_m"), c.src(pa)});
            }
            y.source = fonte_documento(r.at("fonte"));
            y.to_confirm = c.vero(r, "da_confermare");
            y.note = c.testo(r, "nota");
            y.src = c.src(pr);
            x.requirements.push_back(y);
        }
        const auto& usi = c.elenco(n, "usi_per_servizio");
        for (std::size_t k = 0; k < usi.size(); ++k) {
            const std::string pu = indice(p + "/usi_per_servizio", k);
            ServiceUsesNorm y;
            y.value = {valori_di(kTipiServizio, usi[k], "tipi_servizio"), riferimenti(usi[k], "usi", pu, c), c.src(pu)};
            y.source = fonte_documento(usi[k].at("fonte"));
            y.to_confirm = c.vero(usi[k], "da_confermare");
            y.note = c.testo(usi[k], "nota");
            y.src = c.src(pu);
            x.service_uses.push_back(y);
        }
        // Versione 2 (K-011): leggi e contratti collettivi sugli orari, cambi dell'ora.
        const auto& reg = c.elenco(n, "regimi");
        for (std::size_t k = 0; k < reg.size(); ++k) x.regimes.push_back(regime(reg[k], indice(p + "/regimi", k), c));
        if (const auto it = n.find("cambi_ora"); it != n.end()) {
            x.clock_source = fonte_documento(it->at("fonte"));
            const auto& date = it->at("date");
            for (std::size_t k = 0; k < date.size(); ++k)
                x.clock_changes.push_back({c.data(date[k].at("data")), c.orario(date[k].at("da")), c.orario(date[k].at("a")),
                                           c.src(indice(p + "/cambi_ora/date", k))});
        }
        for (const auto& w : c.elenco(n, "parole_sulla_salute")) x.health_words.push_back(w.get<std::string>());   // versione 4 (K-018)
        x.note = c.testo(n, "nota");
        x.src = c.src(p);
        pk.norms.push_back(x);
    }
}

void luoghi(const JsonDati& d, Package& pk) {
    const Conversione c("luoghi.json");
    const auto& pubblici = c.elenco(d, "luoghi");
    for (std::size_t i = 0; i < pubblici.size(); ++i) {
        const auto& l = pubblici[i];
        const std::string p = indice("/luoghi", i);
        Place x;
        x.code = l.at("codice").get<std::string>();
        x.type = valore_di<PlaceType>({{"fermata", PlaceType::Stop}, {"scuola", PlaceType::School}, {"centro", PlaceType::Center},
                                      {"rimessa", PlaceType::Depot}, {"ricovero_esterno", PlaceType::ExternalShelter},
                                      {"punto_sosta", PlaceType::Parking}, {"punto_trasbordo", PlaceType::TransferPoint}},
                                     l.at("tipo").get<std::string>());
        x.name = l.at("nome").get<std::string>();
        x.alt_names = c.testi(l, "nomi_alternativi");
        x.municipality = l.at("comune").get<std::string>();
        x.coord = c.coordinate_opz(l, "coordinate");
        x.external = c.esterni(l);
        limiti_del_luogo(l, p, c, x);
        if (l.contains("trasbordo")) {
            const auto& t = l.at("trasbordo");
            x.transfer = TransferAuthorization{t.at("autorizzato_da").get<std::string>(), c.data(t.at("data")),
                                               c.testo(t, "documento"), c.vero(t, "a_voce"), c.testo(t, "nota"),
                                               c.src(p + "/trasbordo")};
        }
        x.sensitive = c.vero(l, "sensibile");   // versione 2
        x.note = c.testo(l, "nota");
        x.src = c.src(p);
        pk.places.push_back(x);
    }
    const auto& privati = c.elenco(d, "luoghi_privati");
    for (std::size_t i = 0; i < privati.size(); ++i) {
        const auto& l = privati[i];
        Place x;
        x.code = l.at("codice").get<std::string>();
        x.is_private = true;
        x.type = l.at("tipo").get<std::string>() == "porta_a_porta" ? PlaceType::DoorToDoor : PlaceType::ExternalShelter;
        x.name = c.testo(l, "nome");
        x.address = c.testo(l, "indirizzo");
        x.municipality = c.testo(l, "comune");
        x.street = c.testo(l, "via");   // versione 3 (K-033): l'indirizzo a campi
        x.number = c.testo(l, "civico");
        x.hamlet = c.testo(l, "frazione");
        x.postcode = c.testo(l, "cap");
        x.coord = c.coordinate_opz(l, "coordinate");
        x.external = c.esterni(l);
        limiti_del_luogo(l, indice("/luoghi_privati", i), c, x);   // versione 4 (K-044), senza note
        x.note = c.testo(l, "nota");
        x.src = c.src(indice("/luoghi_privati", i));
        pk.places.push_back(x);
    }
}

void tratti(const JsonDati& d, Package& pk) {
    const Conversione c("tratti.json");
    const auto& v = d.at("tratti");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/tratti", i);
        RoadSegment s;
        s.code = v[i].at("codice").get<std::string>();
        s.name = c.testo(v[i], "nome");
        s.from = c.ref(v[i], "da", p);
        s.to = c.ref(v[i], "a", p);
        s.both_directions = v[i].at("entrambi_i_sensi").get<bool>();
        s.limits = limiti(v[i].at("limiti"), p + "/limiti", c);
        s.note = c.testo(v[i], "nota");
        s.src = c.src(p);
        pk.segments.push_back(s);
    }
}

RuleSource fonte(const JsonDati& f) {
    return RuleSource{Conversione::testo(f, "documento"), f.at("punto").get<std::string>(), Conversione::testo(f, "riferimenti")};
}

PassengerCondition condizione(const JsonDati& j) {
    PassengerCondition c;
    c.grades = valori_di(kGradi, j, "gradi");
    c.group_types = valori_di(kTipiGruppo, j, "tipi_gruppo");
    c.needs = valori_di(kEsigenze, j, "esigenze");
    c.service_kinds = valori_di(kTipiServizio, j, "tipi_servizio");
    c.center_types = valori_di(kTipiCentro, j, "tipi_centro");
    c.seats_over = Conversione::intero(j, "posti_passeggeri_oltre");
    return c;
}

PassengerSet insieme(const JsonDati& j) {
    return PassengerSet{valori_di(kGradi, j, "gradi"), valori_di(kTipiGruppo, j, "tipi_gruppo")};
}

void regolamenti(const JsonDati& d, Package& pk) {
    const Conversione c("regolamenti.json");
    const auto& v = d.at("regolamenti");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& r = v[i];
        const std::string p = indice("/regolamenti", i);
        const std::string pp = p + "/parametri";
        const auto& par = r.at("parametri");
        Regulation x;
        x.code = r.at("codice").get<std::string>();
        x.authority = r.at("ente").get<std::string>();
        x.title = r.at("titolo").get<std::string>();
        x.document = r.at("documento").get<std::string>();
        x.valid_from = c.data_opz(r, "valido_dal");
        x.valid_to = c.data_opz(r, "valido_al");
        const auto valore = [&](const char* k) -> std::optional<ValueRule> {
            if (!par.contains(k)) return std::nullopt;
            return ValueRule{par.at(k).at("valore").get<int>(), fonte(par.at(k).at("fonte")), c.src(pp + "/" + k)};
        };
        const auto per_grado = [&](const char* k) -> std::optional<GradeValuesRule> {
            if (!par.contains(k)) return std::nullopt;
            GradeValuesRule g;
            for (const auto& gv : par.at(k).at("valori")) g.values.push_back({valori_di(kGradi, gv, "gradi"), gv.at("valore").get<int>()});
            g.source = fonte(par.at(k).at("fonte"));
            g.src = c.src(pp + "/" + k);
            return g;
        };
        const auto regola = [&](const char* k) -> std::optional<ConditionsRule> {
            if (!par.contains(k)) return std::nullopt;
            ConditionsRule cr;
            for (const auto& cond : par.at(k).at("condizioni")) cr.conditions.push_back(condizione(cond));
            cr.source = fonte(par.at(k).at("fonte"));
            cr.src = c.src(pp + "/" + k);
            return cr;
        };
        x.max_wait_before_min = valore("attesa_massima_prima_minuti");
        x.max_wait_after_min = valore("attesa_massima_dopo_minuti");
        x.max_transfer_wait_min = valore("attesa_massima_trasbordo_minuti");   // versione 7 (K-041)
        x.max_home_stop_m = valore("distanza_massima_casa_fermata_m");
        x.max_stop_school_m = valore("distanza_massima_fermata_scuola_m");
        x.min_stop_distance_m = valore("distanza_minima_tra_fermate_m");
        x.min_home_school_m = per_grado("distanza_minima_casa_scuola_m");
        x.min_pupils = per_grado("alunni_minimi_per_servizio");
        x.max_ride_min = per_grado("durata_massima_a_bordo_minuti");
        x.assistant = regola("assistente_a_bordo");
        x.adult_at_dropoff = regola("adulto_alla_discesa");
        if (par.contains("discesa_senza_adulto_con_autorizzazione")) {
            const auto& j = par.at("discesa_senza_adulto_con_autorizzazione");
            x.dropoff_without_adult = GradesRule{valori_di(kGradi, j, "gradi"), fonte(j.at("fonte")),
                                                 c.src(pp + "/discesa_senza_adulto_con_autorizzazione")};
        }
        if (par.contains("passeggeri_in_piedi")) {
            const auto& j = par.at("passeggeri_in_piedi");
            x.standing = StandingRule{valori_di(kGradi, j, "non_ammessi_per_gradi"), c.intero(j, "durata_massima_minuti"),
                                      c.decimale(j, "km_massimi"), fonte(j.at("fonte")), c.src(pp + "/passeggeri_in_piedi"),
                                      riferimenti(j, "usi_dei_mezzi", pp + "/passeggeri_in_piedi", c)};   // usi: versione 4 (K-028)
        }
        if (par.contains("usi_dei_mezzi")) {   // versione 2
            const auto& j = par.at("usi_dei_mezzi");
            const std::string pj = pp + "/usi_dei_mezzi";
            ServiceUsesRule u;
            const auto& valori = j.at("valori");
            for (std::size_t k = 0; k < valori.size(); ++k) {
                const std::string pv = indice(pj + "/valori", k);
                u.values.push_back({valori_di(kTipiServizio, valori[k], "tipi_servizio"), riferimenti(valori[k], "usi", pv, c), c.src(pv)});
            }
            u.source = fonte(j.at("fonte"));
            u.src = c.src(pj);
            x.vehicle_uses = u;
        }
        if (par.contains("autorizzazione_del_committente")) {   // versione 2
            const auto& j = par.at("autorizzazione_del_committente");
            x.client_authorization = ClientAuthorizationRule{valori_di(kTipiServizio, j, "tipi_servizio"), fonte(j.at("fonte")),
                                                             c.src(pp + "/autorizzazione_del_committente")};
        }
        if (par.contains("finestra_centri")) {   // versione 5 (K-032)
            const auto& j = par.at("finestra_centri");
            CenterWindowRule w;
            for (const auto& y : j.at("valori"))
                w.values.push_back({valori_di(kTipiCentro, y, "tipi_centro"), c.intero(y, "andata_minuti"), c.intero(y, "ritorno_minuti"),
                                    y.contains("orario_fisso")});
            w.source = fonte(j.at("fonte"));
            w.src = c.src(pp + "/finestra_centri");
            x.center_window = w;
        }
        if (par.contains("salita_fuori_casa")) {   // versione 6 (K-033)
            const auto& j = par.at("salita_fuori_casa");
            BoardingOutsideRule b;
            b.document = j.at("documento").get<std::string>() == "obbligatorio" ? BoardingDocument::Required : BoardingDocument::Advised;
            b.source = fonte(j.at("fonte"));
            b.note = c.testo(j, "nota");
            b.src = c.src(pp + "/salita_fuori_casa");
            x.boarding_outside = b;
        }
        if (par.contains("combinazioni_vietate")) {
            const auto& j = par.at("combinazioni_vietate");
            CombinationsRule cr;
            for (const auto& k : j.at("combinazioni")) cr.combinations.push_back({insieme(k.at("primo")), insieme(k.at("secondo"))});
            cr.source = fonte(j.at("fonte"));
            cr.src = c.src(pp + "/combinazioni_vietate");
            x.forbidden = cr;
        }
        x.src = c.src(p);
        pk.regulations.push_back(x);
    }
}

void festivita(const JsonDati& d, Package& pk) {
    const Conversione c("festivita.json");
    const auto& v = d.at("festivita");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& f = v[i];
        const std::string p = indice("/festivita", i);
        HolidayCalendar x;
        x.code = f.at("codice").get<std::string>();
        x.name = f.at("nome").get<std::string>();
        x.country = f.at("paese").get<std::string>();
        x.territory = c.testo(f, "territorio");
        x.source = fonte_documento(f.at("fonte"));
        const auto& date = f.at("date");
        for (std::size_t j = 0; j < date.size(); ++j)
            x.days.push_back({c.data(date[j].at("data")), date[j].at("nome").get<std::string>(), c.vero(date[j], "da_confermare"),
                              c.testo(date[j], "nota"), c.src(indice(p + "/date", j))});
        x.note = c.testo(f, "nota");
        x.src = c.src(p);
        pk.holidays.push_back(x);
    }
}

void calendari(const JsonDati& d, Package& pk) {
    const Conversione c("calendari.json");
    const auto& v = d.at("calendari");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& k = v[i];
        const std::string p = indice("/calendari", i);
        Calendar x;
        x.code = k.at("codice").get<std::string>();
        x.name = c.testo(k, "nome");
        x.external = c.esterni(k);
        x.base = c.ref_opz(k, "base", p);
        x.range = {c.data(k.at("dal")), c.data(k.at("al"))};
        x.days = c.giorni(k.at("giorni"));
        const auto date = [&](const char* campo, std::vector<DayEntry>& out) {
            const auto& e = c.elenco(k, campo);
            for (std::size_t j = 0; j < e.size(); ++j) out.push_back({c.data(e[j]), c.src(indice(p + "/" + campo, j))});
        };
        date("date_aggiunte", x.added);
        date("date_tolte", x.removed);
        // Versione 2: giorni di altri calendari o delle festivita' aggiunti e tolti (la versione 1 non li ha).
        const auto collegamenti = [&](const char* campo, std::vector<CalendarLink>& out) {
            if (!k.contains(campo)) return;
            const auto& o = k.at(campo);
            const std::string pc = p + "/" + campo;
            for (const auto& [chiave, tipo] : {std::pair<const char*, CalendarLinkKind>{"calendari", CalendarLinkKind::Calendar},
                                               {"festivita", CalendarLinkKind::Holidays}}) {
                const auto& e = c.elenco(o, chiave);
                for (std::size_t j = 0; j < e.size(); ++j)
                    out.push_back({tipo, Ref{e[j].get<std::string>(), c.src(indice(pc + "/" + chiave, j))}});
            }
        };
        collegamenti("aggiunge", x.adds);
        collegamenti("toglie", x.removes);
        const auto& sosp = c.elenco(k, "sospensioni");
        for (std::size_t j = 0; j < sosp.size(); ++j)
            x.suspensions.push_back({{c.data(sosp[j].at("dal")), c.data(sosp[j].at("al"))}, sosp[j].at("motivo").get<std::string>(),
                                     c.src(indice(p + "/sospensioni", j))});
        x.src = c.src(p);
        pk.calendars.push_back(x);
    }
}

void scuole(const JsonDati& d, Package& pk) {
    const Conversione c("scuole.json");
    const auto& v = d.at("scuole");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& s = v[i];
        const std::string p = indice("/scuole", i);
        School x;
        x.code = s.at("codice").get<std::string>();
        x.name = s.at("nome").get<std::string>();
        x.place = c.ref(s, "luogo", p);
        x.kind = s.at("tipo").get<std::string>() == "scuola" ? InstituteKind::School : InstituteKind::Center;
        if (s.contains("grado")) x.grade = valore_di(kGradi, s.at("grado").get<std::string>());
        if (s.contains("tipo_centro")) {
            x.center_type = valore_di(kTipiCentro, s.at("tipo_centro").at("valore").get<std::string>());
            x.center_type_description = c.testo(s.at("tipo_centro"), "descrizione");
        }
        x.external = c.esterni(s);
        const auto& orari = c.elenco(s, "orari");   // dalla versione 2 un centro di terapie puo' non averli (K-032)
        for (std::size_t j = 0; j < orari.size(); ++j) {
            const auto& o = orari[j];
            const std::string po = indice(p + "/orari", j);
            Timetable t;
            t.period = {c.data(o.at("dal")), c.data(o.at("al"))};
            t.days = c.giorni(o.at("giorni"));
            t.start = c.orario(o.at("inizio"));
            t.end = c.orario(o.at("fine"));
            t.arrive_by = c.orario_opz(o, "arrivo_entro");
            if (o.contains("attesa_concordata")) {
                const auto& a = o.at("attesa_concordata");
                t.wait = AgreedWait{a.at("prima_minuti").get<int>(), a.at("dopo_minuti").get<int>(),
                                    a.at("accordo").get<std::string>(), c.src(po + "/attesa_concordata")};
            }
            for (const auto& a : c.elenco(o, "orari_autorizzati"))
                t.authorized.push_back({a.at("tipo").get<std::string>() == "arrivo" ? AuthorizedTimeKind::Arrival : AuthorizedTimeKind::Pickup,
                                        c.orario(a.at("orario")), a.at("accordo").get<std::string>()});
            t.src = c.src(po);
            x.timetables.push_back(t);
        }
        x.max_ride_min = c.intero(s, "durata_massima_a_bordo_minuti");
        x.earliest_boarding = c.orario_opz(s, "salita_non_prima_di");
        x.calendar = c.ref_opz(s, "calendario", p);   // versione 2 (K-032)
        x.src = c.src(p);
        pk.schools.push_back(x);
    }
}

void committenti(const JsonDati& d, Package& pk) {
    const Conversione c("committenti.json");
    const auto& v = d.at("committenti");
    for (std::size_t i = 0; i < v.size(); ++i)
        pk.clients.push_back({v[i].at("codice").get<std::string>(), v[i].at("nome").get<std::string>(), c.esterni(v[i]), false, {},
                              c.src(indice("/committenti", i))});
    // Versione 2 (K-012): i committenti privati. Nome e nota sono personali: senza il permesso non arrivano dalla cassaforte.
    const auto& w = c.elenco(d, "committenti_privati");
    for (std::size_t i = 0; i < w.size(); ++i)
        pk.clients.push_back({w[i].at("codice").get<std::string>(), c.testo(w[i], "nome"), c.esterni(w[i]), true, c.testo(w[i], "nota"),
                              c.src(indice("/committenti_privati", i))});
}

VehicleRules regole(const JsonDati& o, const std::string& p, const Conversione& c) {
    VehicleRules r;
    r.src = c.src(p);
    if (!o.contains("regole")) return r;
    const auto& j = o.at("regole");
    r.min_seats = c.intero(j, "posti_minimi");
    r.max_seats = c.intero(j, "posti_massimi");
    if (j.contains("pedana_obbligatoria")) r.ramp_required = j.at("pedana_obbligatoria").get<bool>();
    r.max_ride_min = c.intero(j, "durata_massima_a_bordo_minuti");
    r.recognized_category = c.testo(j, "categoria_riconosciuta");
    r.src = c.src(p + "/regole");
    return r;
}

void contratti(const JsonDati& d, Package& pk) {
    const Conversione c("contratti.json");
    const auto& v = d.at("contratti");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& k = v[i];
        const std::string p = indice("/contratti", i);
        Contract x;
        x.code = k.at("codice").get<std::string>();
        x.name = c.testo(k, "nome");
        x.client = c.ref(k, "committente", p);
        x.company = c.ref(k, "azienda", p);
        x.regulation = c.ref(k, "regolamento", p);
        x.valid_from = c.data_opz(k, "valido_dal");
        x.valid_to = c.data_opz(k, "valido_al");
        x.escort_provider = k.at("assistente_fornito_da").get<std::string>() == "azienda" ? EscortProvider::Company : EscortProvider::Client;
        x.rules = regole(k, p, c);
        x.external = c.esterni(k);
        x.src = c.src(p);
        pk.contracts.push_back(x);
    }
}

void gruppi_servizi(const JsonDati& d, Package& pk) {
    const Conversione c("gruppi_servizi.json");
    const auto& v = d.at("gruppi_servizi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/gruppi_servizi", i);
        ServiceLot x;
        x.code = v[i].at("codice").get<std::string>();
        x.name = c.testo(v[i], "nome");
        x.contract = c.ref(v[i], "contratto", p);
        const auto& s = v[i].at("servizi");
        for (std::size_t k = 0; k < s.size(); ++k) x.services.push_back({s[k].get<std::string>(), c.src(indice(p + "/servizi", k))});
        x.src = c.src(p);
        pk.lots.push_back(x);
    }
}

Passenger passeggero(const JsonDati& j, const std::string& p, const Conversione& c) {
    Passenger x;
    x.code = j.at("codice").get<std::string>();
    x.name = c.testo(j, "nome");
    if (j.contains("casa")) {
        const auto& h = j.at("casa");
        x.home = Home{c.testo(h, "indirizzo"), c.testo(h, "comune"), c.coordinate_opz(h, "coordinate")};
    }
    const auto& stato = j.at("stato");
    const std::string tipo = stato.at("tipo").get<std::string>();
    x.status = tipo == "attivo" ? PassengerStatus::Active : tipo == "sospeso" ? PassengerStatus::Suspended : PassengerStatus::Unlocked;
    x.status_reference = c.testo(stato, "riferimento");
    const auto assegnazione = [&](const char* k) -> std::optional<StopAssignment> {
        if (!j.contains(k)) return std::nullopt;
        const auto& a = j.at(k);
        return StopAssignment{c.ref(a, "luogo", p + "/" + k),
                              a.at("assegnazione").get<std::string>() == "bloccata" ? Assignment::Locked : Assignment::Proposed};
    };
    x.boarding = assegnazione("salita");
    x.alighting = assegnazione("discesa");
    x.reason = c.testo(j, "motivo");
    if (j.contains("esigenze")) {
        const auto& e = j.at("esigenze");
        const std::string carrozzina = c.testo(e, "carrozzina");
        x.needs.wheelchair = carrozzina == "sulla_carrozzina" ? WheelchairUse::Seated
                             : carrozzina == "piegata"        ? WheelchairUse::Folded
                                                              : WheelchairUse::None;
        x.needs.folded_aids = c.intero(e, "ausili_piegati").value_or(0);
        x.needs.assistant = c.vero(e, "assistente");
        x.needs.other = c.testo(e, "altro");
    }
    x.src = c.src(p);
    return x;
}

void servizi(const JsonDati& d, Package& pk) {
    const Conversione c("servizi.json");
    const auto& v = d.at("servizi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& s = v[i];
        const std::string p = indice("/servizi", i);
        Service x;
        x.code = s.at("codice").get<std::string>();
        x.name = c.testo(s, "nome");
        x.external = c.esterni(s);
        // Il tipo del servizio e quello del gruppo sono dati particolari obbligatori: mancano solo a chi non puo' leggerli. K-017:
        // allora non sono noti, mai un altro tipo (prima diventavano "altro" e il piano ne applicava i requisiti).
        x.kind = s.contains("tipo") ? MaybeKnown<ServiceKind>(valore_di(kTipiServizio, s.at("tipo").get<std::string>()))
                                    : MaybeKnown<ServiceKind>::unknown();
        x.kind_description = c.testo(s, "tipo_descrizione");
        x.contract = c.ref(s, "contratto", p);
        x.calendar = c.ref(s, "calendario", p);
        const auto& lib = s.at("liberta_oraria");
        x.freedom = lib.at("tipo").get<std::string>() == "libera" ? TimeFreedom::Free : TimeFreedom::Fixed;
        x.agree_threshold_min = c.intero(lib, "soglia_da_concordare_minuti");
        x.rules = regole(s, p, c);
        x.competences = riferimenti(s, "competenze_richieste", p, c);   // versione 2
        if (s.contains("individualizzato")) x.individual = s.at("individualizzato").get<bool>();   // versione 4 (K-021)
        const auto& gruppi = s.at("domanda").at("gruppi");
        for (std::size_t k = 0; k < gruppi.size(); ++k) {
            const auto& g = gruppi[k];
            const std::string pg = indice(p + "/domanda/gruppi", k);
            PassengerGroup y;
            y.code = g.at("codice").get<std::string>();
            y.name = c.testo(g, "nome");
            y.type = g.contains("tipo") ? MaybeKnown<GroupType>(valore_di(kTipiGruppo, g.at("tipo").get<std::string>()))
                                        : MaybeKnown<GroupType>::unknown();
            y.type_description = c.testo(g, "tipo_descrizione");
            y.direction = g.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
            y.school = c.ref_opz(g, "scuola", pg);
            if (g.contains("finestra"))
                y.window = TimeWindow{c.orario(g.at("finestra").at("dalle")), c.orario(g.at("finestra").at("alle"))};
            const std::string conteggi = g.at("conteggi").get<std::string>();
            y.counts = conteggi == "esatti" ? CountKind::Exact : conteggi == "stimati" ? CountKind::Estimated : CountKind::Unknown;
            const auto& fermate = g.at("fermate");
            for (std::size_t f = 0; f < fermate.size(); ++f) {
                const std::string pf = indice(pg + "/fermate", f);
                y.stops.push_back({c.ref(fermate[f], "luogo", pf), c.intero(fermate[f], "salgono").value_or(0),
                                   c.intero(fermate[f], "scendono").value_or(0), c.intero(fermate[f], "carrozzine").value_or(0),
                                   c.intero(fermate[f], "ausili_piegati").value_or(0), c.src(pf)});
            }
            y.assistant_required = c.vero(g, "assistente_richiesto");
            const auto& pass = c.elenco(g, "passeggeri");
            for (std::size_t q = 0; q < pass.size(); ++q) y.passengers.push_back(passeggero(pass[q], indice(pg + "/passeggeri", q), c));
            y.src = c.src(pg);
            x.groups.push_back(y);
        }
        x.src = c.src(p);
        pk.services.push_back(x);
    }
}

void corse(const JsonDati& d, Package& pk) {
    const Conversione c("corse.json");
    const auto& v = d.at("corse");
    pk.trips.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& t = v[i];
        const std::string p = indice("/corse", i);
        Trip x;
        x.code = t.at("codice").get<std::string>();
        x.name = c.testo(t, "nome");
        x.external = c.esterni(t);
        const auto& serv = t.at("servizi");
        for (std::size_t k = 0; k < serv.size(); ++k) x.services.push_back({serv[k].get<std::string>(), c.src(indice(p + "/servizi", k))});
        x.calendar = c.ref(t, "calendario", p);
        const auto& passaggi = t.at("passaggi");
        x.passages.reserve(passaggi.size());
        for (std::size_t k = 0; k < passaggi.size(); ++k) {
            const auto& j = passaggi[k];
            const std::string pp = indice(p + "/passaggi", k);
            Passage y;
            y.place = c.ref(j, "luogo", pp);
            y.time = c.orario(j.at("orario"));
            y.departure = c.orario_opz(j, "partenza");
            y.transit = c.vero(j, "transito");
            const auto& persone = c.elenco(j, "persone");
            for (std::size_t q = 0; q < persone.size(); ++q) {
                const std::string pq = indice(pp + "/persone", q);
                y.persons.push_back({c.ref(persone[q], "gruppo", pq), c.intero(persone[q], "salgono").value_or(0),
                                     c.intero(persone[q], "scendono").value_or(0), c.src(pq)});
            }
            const std::string assistente = c.testo(j, "assistente");
            y.assistant = assistente == "sale" ? AssistantMove::Boards : assistente == "scende" ? AssistantMove::Alights : AssistantMove::None;
            const auto& trasbordi = c.elenco(j, "trasbordi");
            for (std::size_t q = 0; q < trasbordi.size(); ++q) {
                const auto& h = trasbordi[q];
                const std::string ph = indice(pp + "/trasbordi", q);
                y.transfers.push_back({h.at("codice").get<std::string>(),
                                       h.at("azione").get<std::string>() == "consegna" ? TransferAction::Deliver : TransferAction::Receive,
                                       c.ref(h, "gruppo", ph), h.at("persone").get<int>(), c.ref_opz(h, "passeggero", ph), c.src(ph)});
            }
            if (j.contains("km")) {
                y.loaded_km = c.decimale(j.at("km"), "pieni");
                y.empty_km = c.decimale(j.at("km"), "vuoti");
            }
            y.src = c.src(pp);
            x.passages.push_back(std::move(y));
        }
        if (t.contains("km_totali")) {
            x.total_loaded_km = c.decimale(t.at("km_totali"), "pieni");
            x.total_empty_km = c.decimale(t.at("km_totali"), "vuoti");
        }
        const auto& coinc = c.elenco(t, "coincidenze");
        for (std::size_t k = 0; k < coinc.size(); ++k) {
            const std::string pc = indice(p + "/coincidenze", k);
            x.connections.push_back({c.ref(coinc[k], "luogo", pc), coinc[k].at("servizio_esterno").get<std::string>(),
                                     c.orario(coinc[k].at("orario")),
                                     coinc[k].at("tipo").get<std::string>() == "aspettare_arrivo" ? ConnectionKind::WaitArrival
                                                                                                  : ConnectionKind::GuaranteeDeparture,
                                     c.src(pc)});
        }
        x.display_text = c.testo(t, "testo_esposto");
        x.src = c.src(p);
        pk.trips.push_back(std::move(x));
    }
}

std::vector<Loan> prestiti(const JsonDati& o, const std::string& p, const Conversione& c) {
    std::vector<Loan> v;
    const auto& e = c.elenco(o, "prestiti");
    for (std::size_t k = 0; k < e.size(); ++k) {
        const std::string pk = indice(p + "/prestiti", k);
        v.push_back({c.ref(e[k], "azienda", pk), e[k].at("accordo").get<std::string>(), c.data_opz(e[k], "dal"), c.data_opz(e[k], "al"),
                     c.src(pk)});
    }
    return v;
}

void mezzi(const JsonDati& d, Package& pk) {
    const Conversione c("mezzi.json");
    const auto& v = d.at("mezzi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& m = v[i];
        const std::string p = indice("/mezzi", i);
        Vehicle x;
        x.code = m.at("codice").get<std::string>();
        x.company = c.ref(m, "azienda", p);
        x.plate = m.at("targa").get<std::string>();
        x.external = c.esterni(m);
        x.category = valore_di(kCategorie, m.at("categoria").get<std::string>());
        x.seats = m.at("posti").get<int>();
        x.standing = c.intero(m, "posti_in_piedi").value_or(0);
        x.wheelchair_places = c.intero(m, "carrozzine").value_or(0);
        x.seats_lost_per_wheelchair = c.intero(m, "posti_persi_per_carrozzina").value_or(0);
        x.has_ramp = c.vero(m, "pedana");
        x.ramp_seconds = c.intero(m, "tempo_pedana_secondi").value_or(0);
        x.aids_in_trunk = c.intero(m, "ausili_bagagliaio").value_or(0);
        if (m.contains("ausili_tra_i_sedili"))
            x.seats_per_aid_between = m.at("ausili_tra_i_sedili").at("posti_occupati").get<int>();
        x.trailer = c.vero(m, "rimorchio");
        if (m.contains("misure")) {
            const auto& j = m.at("misure");
            x.dims = Dimensions{c.decimale(j, "lunghezza_m"), c.decimale(j, "larghezza_m"), c.decimale(j, "altezza_m"),
                                c.decimale(j, "massa_t"), c.decimale(j, "sbalzo_posteriore_m")};
        }
        if (m.contains("alimentazione")) {
            const auto& j = m.at("alimentazione");
            x.power.fuel = valore_di<Fuel>({{"gasolio", Fuel::Diesel}, {"benzina", Fuel::Petrol}, {"metano", Fuel::Methane},
                                            {"gpl", Fuel::Lpg}, {"ibrido", Fuel::Hybrid}, {"elettrico", Fuel::Electric},
                                            {"idrogeno", Fuel::Hydrogen}, {"altro", Fuel::Other}},
                                           j.at("tipo").get<std::string>());
            x.power.description = c.testo(j, "descrizione");
            x.power.battery_kwh = c.decimale(j, "batteria_kwh");
            x.power.consumption_kwh_km = c.decimale(j, "consumo_kwh_km");
            x.power.min_charge_percent = c.intero(j, "carica_minima_percento");
        }
        x.daily_fixed_cost = c.decimale(m, "costo_fisso_giornaliero");
        x.cost_per_km = c.decimale(m, "costo_al_km");
        x.hypothetical = c.vero(m, "ipotetico");
        // Versione 2: uso, autorizzazioni a un uso in piu', vincolo di destinazione, scorta, prestiti.
        x.use = c.ref_opz(m, "uso", p);
        const auto& aut = c.elenco(m, "autorizzazioni_uso");
        for (std::size_t k = 0; k < aut.size(); ++k) {
            const std::string pa = indice(p + "/autorizzazioni_uso", k);
            x.use_authorizations.push_back({c.ref(aut[k], "uso", pa), aut[k].at("ente").get<std::string>(),
                                            aut[k].at("riferimento").get<std::string>(), {c.data(aut[k].at("dal")), c.data(aut[k].at("al"))},
                                            c.testo(aut[k], "prescrizioni"), c.src(pa)});
        }
        if (m.contains("vincolo_destinazione")) {
            const auto& j = m.at("vincolo_destinazione");
            const std::string pv = p + "/vincolo_destinazione";
            DestinationConstraint v;
            v.kinds = valori_di(kTipiServizio, j.at("ammessi"), "tipi_servizio");
            v.contracts = riferimenti(j.at("ammessi"), "contratti", pv + "/ammessi", c);
            v.until = c.data_opz(j, "fino_al");
            v.source = j.at("fonte").get<std::string>();
            v.note = c.testo(j, "nota");
            v.src = c.src(pv);
            x.constraint = v;
        }
        x.spare = c.vero(m, "scorta");
        x.loans = prestiti(m, p, c);
        x.src = c.src(p);
        pk.vehicles.push_back(x);
    }
}

void rimesse(const JsonDati& d, Package& pk) {
    const Conversione c("rimesse.json");
    const auto& v = d.at("rimesse");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/rimesse", i);
        pk.depots.push_back({v[i].at("codice").get<std::string>(), c.ref(v[i], "luogo", p), c.ref(v[i], "azienda", p),
                             v[i].at("ricarica").get<bool>(), c.intero(v[i], "posti_mezzi"), c.src(p)});
    }
}

void tempi_sosta(const JsonDati& d, Package& pk) {
    const Conversione c("tempi_sosta.json");
    const auto& t = d.at("tempi");
    DwellTimes x;
    x.per_stop_s = c.intero(t, "fissa_per_fermata_secondi");
    for (const auto& j : c.elenco(t, "per_passeggero")) {
        const std::string tipo = j.at("tipo").get<std::string>();
        x.per_passenger.push_back({tipo == "studente" ? DwellKind::Student : tipo == "infanzia" ? DwellKind::Kindergarten : DwellKind::Disabled,
                                   j.at("salita_secondi").get<int>(), j.at("discesa_secondi").get<int>()});
    }
    x.school_unload_s = c.intero(t, "scarico_a_scuola_secondi");
    x.src = c.src("/tempi");
    pk.dwell = x;
}

std::optional<HoursLimits> limiti_ore(const JsonDati& o, const char* k) {
    if (!o.contains(k)) return std::nullopt;
    const auto& j = o.at(k);
    return HoursLimits{Conversione::decimale(j, "giorno"), Conversione::decimale(j, "settimana"), Conversione::decimale(j, "mese")};
}

void persone(const JsonDati& d, Package& pk) {
    const Conversione c("persone.json");
    const auto& v = d.at("persone");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& s = v[i];
        const std::string p = indice("/persone", i);
        Person x;
        x.code = s.at("codice").get<std::string>();
        x.company = c.ref(s, "azienda", p);
        // Ruoli e rapporto sono dati personali obbligatori: mancano solo a chi non puo' leggerli (cassaforte, K-010).
        for (const auto& r : c.elenco(s, "ruoli")) x.roles.push_back(r.get<std::string>() == "autista" ? PersonRole::Driver : PersonRole::Escort);
        x.name = c.testo(s, "nome");
        if (s.contains("casa")) {
            const auto& h = s.at("casa");
            x.home = Home{c.testo(h, "indirizzo"), c.testo(h, "comune"), c.coordinate_opz(h, "coordinate")};
        }
        x.base_place = c.ref_opz(s, "presa_servizio", p);
        x.usual_vehicle = c.ref_opz(s, "mezzo_abituale", p);
        x.hypothetical = c.vero(s, "ipotetica");
        if (s.contains("rapporto")) {
            const auto& rap = s.at("rapporto");
            x.employment = valore_di<EmploymentKind>(
                {{"titolare", EmploymentKind::Owner}, {"collaboratore_familiare", EmploymentKind::FamilyHelper}, {"socio", EmploymentKind::Partner},
                 {"dipendente_tempo_pieno", EmploymentKind::FullTime}, {"dipendente_part_time", EmploymentKind::PartTime},
                 {"a_chiamata", EmploymentKind::OnCall}, {"tempo_determinato", EmploymentKind::FixedTerm}, {"stagionale", EmploymentKind::Seasonal},
                 {"autonomo", EmploymentKind::SelfEmployed}, {"volontario", EmploymentKind::Volunteer}, {"altro", EmploymentKind::Other}},
                rap.at("tipo").get<std::string>());
            x.employment_description = c.testo(rap, "descrizione");
        } else {
            x.employment = EmploymentKind::Other;
        }
        if (s.contains("contratto_collettivo")) {
            x.agreement_code = s.at("contratto_collettivo").at("codice").get<std::string>();
            x.agreement_name = s.at("contratto_collettivo").at("nome").get<std::string>();
        }
        const auto& ore = c.elenco(s, "ore");
        for (std::size_t k = 0; k < ore.size(); ++k)
            x.hours.push_back({c.data_opz(ore[k], "dal"), c.data_opz(ore[k], "al"), limiti_ore(ore[k], "previste"),
                               limiti_ore(ore[k], "massime"), c.src(indice(p + "/ore", k))});
        const auto& disp = c.elenco(s, "disponibilita");
        for (std::size_t k = 0; k < disp.size(); ++k)
            x.availability.push_back({c.data_opz(disp[k], "dal"), c.data_opz(disp[k], "al"), c.giorni(disp[k].at("giorni")),
                                      c.orario(disp[k].at("dalle")), c.orario(disp[k].at("alle")), c.src(indice(p + "/disponibilita", k))});
        const auto& costi = c.elenco(s, "costo_orario");
        for (std::size_t k = 0; k < costi.size(); ++k)
            x.hourly_cost.push_back({c.data_opz(costi[k], "dal"), c.data_opz(costi[k], "al"), costi[k].at("valore").get<double>(),
                                     c.src(indice(p + "/costo_orario", k))});
        const auto& abil = c.elenco(s, "abilitazioni");
        for (std::size_t k = 0; k < abil.size(); ++k) {
            const std::string pa = indice(p + "/abilitazioni", k);
            x.licences.push_back({c.ref(abil[k], "tipo", pa), c.data_opz(abil[k], "scadenza"), c.testo(abil[k], "riferimento"), c.src(pa)});
        }
        const auto& aut = c.elenco(s, "autorizzazioni");
        for (std::size_t k = 0; k < aut.size(); ++k) {
            const std::string pa = indice(p + "/autorizzazioni", k);
            x.authorizations.push_back({c.ref(aut[k], "committente", pa), c.testo(aut[k], "riferimento"), c.data_opz(aut[k], "scadenza"), c.src(pa)});
        }
        x.competences = riferimenti(s, "competenze", p, c);
        const auto& pref = c.elenco(s, "preferenze");
        for (std::size_t k = 0; k < pref.size(); ++k) {
            const auto& j = pref[k];
            const std::string pp = indice(p + "/preferenze", k);
            Preference y;
            y.kind = valore_di<PreferenceKind>({{"giorni_liberi", PreferenceKind::FreeDays}, {"fascia_oraria", PreferenceKind::TimeWindow},
                                                {"evita_turni", PreferenceKind::AvoidShifts}, {"pausa_massima", PreferenceKind::MaxBreak},
                                                {"altro", PreferenceKind::Other}},
                                               j.at("tipo").get<std::string>());
            y.from = c.data_opz(j, "dal");
            y.to = c.data_opz(j, "al");
            if (j.contains("giorni")) y.days = c.giorni(j.at("giorni"));
            y.start = c.orario_opz(j, "dalle").value_or(0);
            y.end = c.orario_opz(j, "alle").value_or(0);
            y.shifts = riferimenti(j, "turni", pp, c);
            y.max_break_min = c.intero(j, "minuti").value_or(0);
            y.description = c.testo(j, "descrizione");
            y.src = c.src(pp);
            x.preferences.push_back(y);
        }
        x.loans = prestiti(s, p, c);
        // Versione 2 (K-011): scelte sugli orari, chiave del rientro, giornate prima del pacchetto (dati personali).
        x.choices = scelte_orari(s, p, c);
        if (s.contains("rientro")) x.return_key = rientro(s.at("rientro"), c.src(p + "/rientro"));
        if (const auto it = s.find("giornate_a_chiamata"); it != s.end())
            x.prior_days = PriorDays{it->at("giornate").get<int>(), c.data(it->at("contate_dal")), c.src(p + "/giornate_a_chiamata")};
        x.note = c.testo(s, "nota");
        x.src = c.src(p);
        pk.persons.push_back(x);
    }
}

void assenze(const JsonDati& d, Package& pk) {
    const Conversione c("assenze.json");
    const auto& v = d.at("assenze");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/assenze", i);
        pk.absences.push_back({c.ref(v[i], "persona", p), c.ref(v[i], "tipo", p), {c.data(v[i].at("dal")), c.data(v[i].at("al"))},
                               c.orario_opz(v[i], "dalle"), c.orario_opz(v[i], "alle"), c.src(p)});
    }
}

void fermi(const JsonDati& d, Package& pk) {
    const Conversione c("fermi.json");
    const auto& v = d.at("fermi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/fermi", i);
        pk.stops.push_back({c.ref(v[i], "mezzo", p), c.ref(v[i], "tipo", p), {c.data(v[i].at("dal")), c.data(v[i].at("al"))},
                            c.orario_opz(v[i], "dalle"), c.orario_opz(v[i], "alle"), c.testo(v[i], "nota"), c.src(p)});
    }
}

std::optional<TripPoint> punto_corsa(const JsonDati& o, const char* k, const std::string& p, const Conversione& c) {
    if (!o.contains(k)) return std::nullopt;
    const std::string pk = p + "/" + k;
    return TripPoint{c.ref(o.at(k), "luogo", pk), c.orario_opz(o.at(k), "orario"), c.src(pk)};
}

LineMark segno_a_mano(const JsonDati& j, const Conversione& c) {
    return {{j.at("riferimento").get<std::string>(), c.data(j.at("data"))}, j.at("utente").get<std::string>()};
}
std::optional<LineMark> scritta_opz(const JsonDati& j, const Conversione& c) {
    return j.contains("scritta") ? std::optional<LineMark>(segno_a_mano(j.at("scritta"), c)) : std::nullopt;
}
std::vector<LineEdit> correzioni_a_mano(const JsonDati& j, const Conversione& c) {
    std::vector<LineEdit> v;
    for (const auto& e : c.elenco(j, "correzioni")) {
        v.push_back({segno_a_mano(e, c), e.at("cosa").get<std::vector<std::string>>()});
        for (const auto& o : Conversione::elenco(e, "ore_di_prima")) {   // versione 3 (K-049)
            const auto &adesso = o.at("adesso"), &prima = o.at("prima");
            v.back().hours_before.push_back({o.at("corsa").get<std::string>(), c.orario(adesso.at("dalle")), c.orario(adesso.at("alle")), c.orario(prima.at("dalle")), c.orario(prima.at("alle")), o.at("ha_girato").get<bool>()});
        }
    }
    return v;
}

// Quello che un turno e' in certi giorni: nella versione 1 di turni.json sta nel turno stesso (p: il suo punto nel file), dalla 2 in ogni sua versione (K-047).
ShiftVersion versione_del_turno(const JsonDati& s, const std::string& p, const Conversione& c) {
    ShiftVersion x;
    x.calendar = c.ref(s, "calendario", p);
    const auto& m = s.at("mezzo");
    x.vehicle_mode = valore_di<ShiftVehicleMode>({{"preciso", ShiftVehicleMode::Specific}, {"abituale", ShiftVehicleMode::Usual},
                                                  {"da_assegnare", ShiftVehicleMode::ToAssign}, {"nessuno", ShiftVehicleMode::None}},
                                                 m.at("modo").get<std::string>());
    x.vehicle = c.ref_opz(m, "codice", p + "/mezzo");
    x.vehicle_src = c.src(p + "/mezzo");
    x.start_place = c.ref(s, "inizio", p);
    x.end_place = c.ref(s, "fine", p);
    const auto& el = s.at("elementi");
    for (std::size_t k = 0; k < el.size(); ++k) {
        const auto& e = el[k];
        const std::string pe = indice(p + "/elementi", k);
        ShiftItem y;
        y.src = c.src(pe);
        if (e.contains("corsa")) {
            y.is_trip = true;
            y.trip.trip = c.ref(e, "corsa", pe);
            y.trip.from = punto_corsa(e, "da", pe, c);
            y.trip.to = punto_corsa(e, "a", pe, c);
            if (e.contains("assistente"))
                y.trip.escort = e.at("assistente").get<std::string>() == "azienda" ? EscortProvider::Company : EscortProvider::Client;
            y.trip.note = c.testo(e, "nota");
        } else {
            y.is_trip = false;
            y.activity.type = c.ref(e, "attivita", pe);
            y.activity.place = c.ref(e, "luogo", pe);
            y.activity.to_place = c.ref_opz(e, "verso", pe);
            y.activity.start = c.orario(e.at("dalle"));
            y.activity.end = c.orario(e.at("alle"));
            y.activity.empty_km = c.decimale(e, "km_vuoti");
            y.activity.calendar = c.ref_opz(e, "calendario", pe);
            if (e.contains("giorni")) y.activity.days = c.giorni(e.at("giorni"));
            y.activity.serves = riferimenti(e, "serve_a", pe, c);
            y.activity.only_with = riferimenti(e, "vale_con", pe, c);
            y.activity.not_with = riferimenti(e, "non_vale_con", pe, c);
            y.activity.note = c.testo(e, "nota");
        }
        x.items.push_back(y);
    }
    x.competences = riferimenti(s, "competenze_richieste", p, c);
    x.note = c.testo(s, "nota");
    x.src = c.src(p);
    return x;
}

void turni(const JsonDati& d, Package& pk) {
    const Conversione c("turni.json");
    const bool con_versioni = d.at("schema_versione").get<int>() >= 2;
    const auto& v = d.at("turni");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& s = v[i];
        const std::string p = indice("/turni", i);
        Shift x;
        x.code = s.at("codice").get<std::string>();
        x.name = c.testo(s, "nome");
        x.company = c.ref(s, "azienda", p);
        x.role = valore_di<ShiftRole>({{"autista", ShiftRole::Driver}, {"assistente", ShiftRole::Escort},
                                       {"secondo_autista", ShiftRole::SecondDriver}},
                                      s.at("ruolo").get<std::string>());
        x.src = c.src(p);
        if (!con_versioni) {
            x.versions.push_back(versione_del_turno(s, p, c));
            pk.shifts.push_back(std::move(x));
            continue;
        }
        if (s.contains("chiusura")) x.closing = ShiftClosing{c.data(s.at("chiusura").at("dal")), scritta_opz(s.at("chiusura"), c)};
        x.mark = scritta_opz(s, c);
        x.edits = correzioni_a_mano(s, c);
        const auto& versioni = s.at("versioni");
        for (std::size_t k = 0; k < versioni.size(); ++k) {
            const auto& j = versioni[k];
            const std::string pv = indice(p + "/versioni", k);
            ShiftVersion y = versione_del_turno(j, pv, c);
            y.number = j.at("numero").get<int>();
            y.born_from = c.intero(j, "nata_da");
            const auto& quando = c.elenco(j, "quando");
            for (std::size_t q = 0; q < quando.size(); ++q) {
                ShiftPeriod z{c.data_opz(quando[q], "dal"), c.data_opz(quando[q], "al"), std::nullopt, c.src(indice(pv + "/quando", q))};
                if (quando[q].contains("giorni")) z.days = c.giorni(quando[q].at("giorni"));
                y.when.push_back(std::move(z));
            }
            y.mark = scritta_opz(j, c);
            y.edits = correzioni_a_mano(j, c);
            x.versions.push_back(std::move(y));
        }
        pk.shifts.push_back(std::move(x));
    }
    for (const auto& t : c.elenco(d, "tolti")) {
        RemovedShift x;
        x.code = t.at("elemento").get<std::string>();
        for (const auto& n : c.elenco(t, "versioni")) x.versions.push_back(n.get<int>());
        x.mark = segno_a_mano(t, c);
        pk.removed_shifts.push_back(std::move(x));
    }
    for (const auto& t : c.elenco(d, "codici_visti")) pk.seen_shifts.push_back(t.get<std::string>());
}

void rotazioni(const JsonDati& d, Package& pk) {
    const Conversione c("rotazioni.json");
    const auto& v = d.at("rotazioni");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& r = v[i];
        const std::string p = indice("/rotazioni", i);
        Rotation x;
        x.code = r.at("codice").get<std::string>();
        x.name = c.testo(r, "nome");
        x.unit = r.at("passo").get<std::string>() == "mese" ? RotationUnit::Month : RotationUnit::Day;
        x.length = r.at("lunghezza").get<int>();
        x.start = c.data(r.at("partenza"));
        x.from = c.data_opz(r, "dal");
        x.to = c.data_opz(r, "al");
        const auto& righe = r.at("righe");
        for (std::size_t k = 0; k < righe.size(); ++k) {
            const std::string pr = indice(p + "/righe", k);
            RotationRow row;
            row.person = c.ref(righe[k], "persona", pr);
            const auto& passi = righe[k].at("passi");
            for (std::size_t q = 0; q < passi.size(); ++q) {
                const std::string pp = indice(pr + "/passi", q);
                RotationStep st;
                st.src = c.src(pp);
                if (passi[q].is_string()) {
                    st.rest = true;
                } else {
                    for (std::size_t z = 0; z < passi[q].size(); ++z)
                        st.shifts.push_back({passi[q][z].get<std::string>(), c.src(indice(pp, z))});
                }
                row.steps.push_back(st);
            }
            row.src = c.src(pr);
            x.rows.push_back(row);
        }
        x.note = c.testo(r, "nota");
        x.src = c.src(p);
        pk.rotations.push_back(std::move(x));
    }
}

void servizi_fissi(const JsonDati& d, Package& pk) {
    const Conversione c("servizi_fissi.json");
    const auto& v = d.at("servizi_fissi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/servizi_fissi", i);
        pk.fixed.push_back({v[i].at("codice").get<std::string>(), c.ref(v[i], "turno", p), c.ref(v[i], "persona", p),
                            c.ref(v[i], "calendario", p), c.testo(v[i], "nota"), c.src(p)});
    }
}

void assegnazioni(const JsonDati& d, Package& pk) {
    const Conversione c("assegnazioni.json");
    const auto& v = d.at("assegnazioni");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/assegnazioni", i);
        pk.day_assignments.push_back({c.data(v[i].at("data")), c.ref(v[i], "turno", p), c.ref_opz(v[i], "persona", p),
                                      c.ref_opz(v[i], "mezzo", p), c.testo(v[i], "nota"), c.src(p)});
    }
}

void blocchi(const JsonDati& d, Package& pk) {
    const Conversione c("blocchi.json");
    const auto& v = d.at("blocchi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string p = indice("/blocchi", i);
        Block x;
        x.code = v[i].at("codice").get<std::string>();
        x.vehicle = c.ref(v[i], "mezzo", p);
        x.trips = riferimenti(v[i], "corse", p, c);
        x.from = c.data_opz(v[i], "dal");
        x.to = c.data_opz(v[i], "al");
        x.strength = v[i].at("forza").get<std::string>() == "tutto_fisso" ? BlockStrength::AllFixed : BlockStrength::VehicleFixed;
        x.note = c.testo(v[i], "nota");
        x.src = c.src(p);
        pk.blocks.push_back(x);
    }
}

// --- Elenco utenti del committente (K-019) -----------------------------------------------------------------------------

Weekday giorno_da(const std::string& g) {
    static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
    for (int i = 0; i < 7; ++i)
        if (g == nomi[i]) return static_cast<Weekday>(i);
    throw std::logic_error("giorno non valido dopo il controllo dello schema");
}

void profili_elenchi(const JsonDati& d, Package& pk) {
    const Conversione c("profili_elenchi.json");
    const auto& v = d.at("profili");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/profili", i);
        ReadingProfile x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.client = c.ref(o, "committente", p);
        x.sheet = c.testo(o, "foglio");
        x.start_month = o.at("mese_inizio_anno").get<int>();
        const auto& e = o.at("codici_esterni");
        x.ext_system = e.at("sistema").get<std::string>();
        x.ext_school_type = e.at("tipo_scuola").get<std::string>();
        x.ext_stop_type = e.at("tipo_fermata").get<std::string>();
        const auto& k = o.at("colonne");
        ReadingProfile::Columns& col = x.columns;
        for (const auto& [campo, dove] : std::vector<std::pair<const char*, std::string*>>{
                 {"nome", &col.name}, {"scuola", &col.school}, {"stato", &col.status}, {"percorsi", &col.routes},
                 {"fermata", &col.stop}, {"comune", &col.town}, {"frazione", &col.hamlet}, {"via", &col.street},
                 {"civico", &col.number}, {"classe", &col.class_number}, {"sezione", &col.section}})
            *dove = c.testo(k, campo);
        const auto& s = o.at("stato");
        x.active_words = c.testi(s, "attivo");
        x.suspended_words = c.testi(s, "sospeso");
        x.note_sep = s.at("separatore_nota").get<std::string>();
        for (const auto& l : o.at("tratte"))
            x.legs.push_back({l.at("sigla").get<std::string>(), l.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound,
                              c.testo(l, "nome")});
        for (const auto& g : o.at("giorni")) x.days.push_back({g.at("sigla").get<std::string>(), giorno_da(g.at("giorno").get<std::string>())});
        for (const auto& q : c.elenco(o, "periodi"))
            x.periods.push_back({q.at("sigla").get<std::string>(), q.at("tratta").get<std::string>(), c.testo(q, "nome")});
        x.company_sep = o.at("percorsi").at("separatore_ditta").get<std::string>();
        const auto& orari = c.elenco(o, "orari");
        for (std::size_t j = 0; j < orari.size(); ++j) {
            const auto& t = orari[j];
            ProfileTimes y;
            y.column = t.at("colonna").get<std::string>();
            y.form = t.at("forma").get<std::string>() == "per_giorno" ? TimesForm::ByDay : TimesForm::ByLeg;
            y.item_sep = t.at("separatore_voci").get<std::string>();
            y.time_sep = t.at("separatore_ora").get<std::string>();
            y.leg_sep = c.testo(t, "separatore_tratta");
            y.days_sep = c.testo(t, "separatore_giorni");
            y.day_start = c.testo(t, "inizio_giorno");
            if (t.contains("date")) {
                const auto& dt = t.at("date");
                y.date_open = dt.at("apertura").get<std::string>();
                y.date_close = dt.at("chiusura").get<std::string>();
                y.date_sep = dt.at("separatore").get<std::string>();
                y.day_month_sep = dt.at("separatore_giorno_mese").get<std::string>();
            }
            y.src = c.src(indice(p + "/orari", j));
            x.times.push_back(std::move(y));
        }
        const auto& ditte = c.elenco(o, "ditte");
        for (std::size_t j = 0; j < ditte.size(); ++j)
            x.companies.push_back({ditte[j].at("testo").get<std::string>(), c.ref(ditte[j], "azienda", indice(p + "/ditte", j))});
        x.src = c.src(p);
        pk.reading_profiles.push_back(std::move(x));
    }
}

// Le parti di un utente dell'elenco che hanno anche un valore di prima (K-020): ognuna da un oggetto JSON con la stessa forma.
ListUserHome casa_utente(const JsonDati& h) {
    return ListUserHome{Conversione::testo(h, "comune"), Conversione::testo(h, "frazione"), Conversione::testo(h, "via"),
                        Conversione::testo(h, "civico")};
}
void stato_utente(const JsonDati& st, ListUser& x) {
    x.active = st.at("tipo").get<std::string>() == "attivo";
    x.status_note = Conversione::testo(st, "nota");
}
void fermata_utente(const Conversione& c, const JsonDati& f, const std::string& pf, ListUser& x) {
    if (f.contains("luogo")) {
        x.stop = c.ref(f, "luogo", pf);
        x.stop_match = f.at("riconosciuta").get<std::string>() == "nome" ? StopMatch::Name : StopMatch::ExternalCode;
    }
    x.stop_text = Conversione::testo(f, "testo");
}
std::vector<ListUserLeg> tratte_utente(const Conversione& c, const JsonDati& v, const std::string& p) {
    std::vector<ListUserLeg> out;
    for (std::size_t j = 0; j < v.size(); ++j) {
        const auto& t = v[j];
        const std::string pt = indice(p, j);
        out.push_back({t.at("sigla").get<std::string>(), c.ref_opz(t, "azienda", pt), Conversione::testo(t, "altra_ditta"), c.src(pt)});
    }
    return out;
}
std::vector<ListUserTime> orari_utente(const Conversione& c, const JsonDati& v, const std::string& p, const std::string& colonna) {
    std::vector<ListUserTime> out;
    for (std::size_t j = 0; j < v.size(); ++j) {
        const auto& t = v[j];
        ListUserTime x{t.at("tratta").get<std::string>(), giorno_da(t.at("giorno").get<std::string>()), Conversione::orario(t.at("ora")),
                       Conversione::testo(t, "periodo"), DateRange{Conversione::data(t.at("dal")), Conversione::data(t.at("al"))},
                       c.src(indice(p, j)), colonna.empty() ? Conversione::testo(t, "colonna") : colonna};
        out.push_back(std::move(x));
    }
    return out;
}
ManualMark segno_a_mano(const JsonDati& o) { return ManualMark{o.at("riferimento").get<std::string>(), Conversione::data(o.at("data"))}; }

// I campi cambiati a mano (K-020), con il valore di prima. Un valore di prima personale manca a chi non puo' leggerlo: per lui il
// campo resta "cambiato a mano" (dato comune), con il valore di prima vuoto.
void campi_a_mano(const Conversione& c, const JsonDati& campi, const std::string& p, ListUser& x) {
    static const std::vector<std::pair<const char*, ListField>> nomi = {
        {"nome", ListField::Name},       {"casa", ListField::Home},       {"scuola", ListField::School},  {"classe", ListField::Class},
        {"sezione", ListField::Section}, {"stato", ListField::Status},    {"fermata", ListField::Stop},   {"tratte", ListField::Routes},
        {"fuori_elenco", ListField::OutOfList}};
    for (const auto& [nome, campo] : nomi) {
        if (!campi.contains(nome)) continue;
        const JsonDati& o = campi.at(nome);
        const std::string pc = p + "/" + nome;
        ManualField m;
        m.field = campo;
        m.mark = segno_a_mano(o);
        m.src = c.src(pc);
        auto prima = std::make_shared<ListUser>();
        const auto it = o.find("prima");
        if (it != o.end()) {
            switch (campo) {
                case ListField::Name: prima->name = it->get<std::string>(); break;
                case ListField::Home: prima->home = casa_utente(*it); break;
                case ListField::School: prima->school = Ref{it->get<std::string>(), c.src(pc + "/prima")}; break;
                case ListField::Class: prima->class_number = it->get<int>(); break;
                case ListField::Section: prima->section = it->get<std::string>(); break;
                case ListField::Status: stato_utente(*it, *prima); break;
                case ListField::Stop: fermata_utente(c, *it, pc + "/prima", *prima); break;
                case ListField::Routes: prima->legs = tratte_utente(c, *it, pc + "/prima"); break;
                case ListField::OutOfList: prima->out_of_list = it->get<bool>(); break;
                case ListField::Times: break;
            }
        }
        m.before = std::move(prima);
        x.manual.push_back(std::move(m));
    }
    const auto& orari = Conversione::elenco(campi, "orari");
    for (std::size_t j = 0; j < orari.size(); ++j) {
        const auto& o = orari[j];
        const std::string pc = indice(p + "/orari", j);
        ManualField m;
        m.field = ListField::Times;
        m.column = o.at("colonna").get<std::string>();
        m.mark = segno_a_mano(o);
        m.src = c.src(pc);
        auto prima = std::make_shared<ListUser>();
        prima->times = orari_utente(c, o.at("prima"), pc + "/prima", m.column);
        m.before = std::move(prima);
        x.manual.push_back(std::move(m));
    }
}

// K-027: i punti dell'utente (per tratta, la storia) e i periodi in cui non frequenta.
void punti_utente(const Conversione& c, const JsonDati& v, const std::string& p, ListUser& x) {
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string pp = indice(p, i);
        UserPoints up;
        up.leg = o.at("tratta").get<std::string>();
        const auto& storia = o.at("storia");
        for (std::size_t j = 0; j < storia.size(); ++j) {
            const auto& e = storia[j];
            const std::string pe = indice(pp + "/storia", j);
            PointEntry y;
            y.from = c.data(e.at("dal"));
            y.mark = ManualMark{e.at("riferimento").get<std::string>(), c.data(e.at("data"))};
            y.origin = e.at("origine").get<std::string>() == "proposta" ? PointOrigin::Proposal : PointOrigin::Manual;
            const std::string fonte = c.testo(e, "fonte");
            y.source = fonte == "fermata_indicata" ? PointSource::IndicatedStop : fonte == "stradario" ? PointSource::StreetTable : PointSource::None;
            y.consent = c.testo(e, "consenso");
            const auto& regole = e.at("regole");
            for (std::size_t k = 0; k < regole.size(); ++k) {
                const auto& r = regole[k];
                const std::string pr = indice(pe + "/regole", k);
                PointRule z;
                if (r.contains("giorni")) {
                    z.all_days = false;
                    z.days = c.giorni(r.at("giorni"));
                }
                z.card_id = r.at("scheda").get<std::string>();
                z.place = c.ref(r, "luogo", pr);
                z.occurrence = r.at("volta").get<int>();
                z.version = r.at("versione").get<int>();
                z.src = c.src(pr);
                y.rules.push_back(std::move(z));
            }
            if (e.contains("sostituita")) y.replaced = segno_a_mano(e.at("sostituita"));
            y.src = c.src(pe);
            up.history.push_back(std::move(y));
        }
        up.src = c.src(pp);
        x.points.push_back(std::move(up));
    }
}
void non_frequenta_utente(const Conversione& c, const JsonDati& v, const std::string& p, ListUser& x) {
    static const std::vector<std::pair<const char*, NotAttendingReason>> motivi = {
        {"famiglia", NotAttendingReason::Family}, {"altro_mezzo", NotAttendingReason::OtherVehicle},
        {"assente", NotAttendingReason::Absent},
        {"altro", NotAttendingReason::Other}};
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        NotAttending y;
        y.from = c.data(o.at("dal"));
        y.to = c.data_opz(o, "al");
        y.legs = Conversione::testi(o, "tratte");
        y.reason = valore_di(motivi, o.at("motivo").get<std::string>());
        y.note = c.testo(o, "nota");
        y.mark = ManualMark{o.at("riferimento").get<std::string>(), c.data(o.at("data"))};
        y.src = c.src(indice(p, i));
        x.not_attending.push_back(std::move(y));
    }
}

void elenco_utenti(const JsonDati& d, Package& pk) {
    const Conversione c("elenco_utenti.json");
    pk.list_last_number = d.at("ultimo_numero").get<int>();
    const auto& v = d.at("elenchi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/elenchi", i);
        ClientList l;
        l.client = c.ref(o, "committente", p);
        l.profile = c.ref(o, "profilo", p);
        l.first_year = std::stoi(o.at("anno_scolastico").get<std::string>().substr(0, 4));
        if (o.contains("ultima_lettura")) {
            l.has_last_reading = true;
            l.last_fingerprint = o.at("ultima_lettura").at("impronta").get<std::string>();
            l.last_complete = o.at("ultima_lettura").at("elenco").get<std::string>() == "completo";
        }
        const auto& utenti = o.at("utenti");
        for (std::size_t k = 0; k < utenti.size(); ++k) {
            const auto& u = utenti[k];
            const std::string pu = indice(p + "/utenti", k);
            ListUser x;
            x.code = u.at("codice").get<std::string>();
            x.name = c.testo(u, "nome");   // personale: manca a chi non puo' leggerlo
            if (u.contains("casa")) x.home = casa_utente(u.at("casa"));
            x.school = c.ref(u, "scuola", pu);
            x.class_number = c.intero(u, "classe");
            x.section = c.testo(u, "sezione");
            stato_utente(u.at("stato"), x);
            if (u.contains("fermata")) fermata_utente(c, u.at("fermata"), pu + "/fermata", x);
            x.legs = tratte_utente(c, c.elenco(u, "tratte"), pu + "/tratte");
            x.times = orari_utente(c, c.elenco(u, "orari"), pu + "/orari", std::string());
            const auto& sblocchi = c.elenco(u, "sblocchi");
            for (std::size_t j = 0; j < sblocchi.size(); ++j) {
                const auto& s = sblocchi[j];
                ListUserUnlock y{s.at("tratta").get<std::string>(), s.at("riferimento").get<std::string>(), c.data(s.at("data")),
                                 c.src(indice(pu + "/sblocchi", j))};
                // K-027 (versione 3): giorni, periodo e "a voce" (chi e' un dato personale: manca a chi non puo' leggerlo).
                if (s.contains("giorni")) {
                    y.all_days = false;
                    y.days = c.giorni(s.at("giorni"));
                }
                y.from = c.data_opz(s, "dal");
                y.to = c.data_opz(s, "al");
                y.by_voice = c.vero(s, "a_voce");
                y.who = c.testo(s, "chi");
                x.unlocks.push_back(std::move(y));
            }
            punti_utente(c, c.elenco(u, "punti"), pu + "/punti", x);
            non_frequenta_utente(c, c.elenco(u, "non_frequenta"), pu + "/non_frequenta", x);
            x.out_of_list = c.vero(u, "fuori_elenco");
            if (u.contains("a_mano")) {
                const JsonDati& m = u.at("a_mano");
                if (m.contains("aggiunto")) x.added = segno_a_mano(m.at("aggiunto"));
                if (m.contains("tolto")) x.removed = segno_a_mano(m.at("tolto"));
                if (m.contains("campi")) campi_a_mano(c, m.at("campi"), pu + "/a_mano/campi", x);
            }
            x.src = c.src(pu);
            l.users.push_back(std::move(x));
        }
        l.src = c.src(p);
        pk.client_lists.push_back(std::move(l));
    }
}

// --- Schede dei servizi (K-021) ---------------------------------------------------------------------------------------------

std::vector<std::string> parole_di(const JsonDati& o, const char* k) { return Conversione::testi(o, k); }

// K-024: il tipo del profilo o di una regola (tipo del servizio e del gruppo, con le descrizioni); non noto se manca (dato particolare
// dalla versione 3, che manca a chi non puo' leggerlo).
std::optional<CardKind> tipo_scheda(const Conversione& c, const JsonDati& sv) {
    if (!sv.contains("tipo") || !sv.contains("tipo_gruppo")) return std::nullopt;
    CardKind k;
    k.kind = valore_di(kTipiServizio, sv.at("tipo").get<std::string>());
    k.kind_description = c.testo(sv, "tipo_descrizione");
    k.group = valore_di(kTipiGruppo, sv.at("tipo_gruppo").get<std::string>());
    k.group_description = c.testo(sv, "tipo_gruppo_descrizione");
    return k;
}

void profili_schede(const JsonDati& d, Package& pk) {
    const Conversione c("profili_schede.json");
    const auto& v = d.at("profili");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/profili", i);
        CardProfile x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.client = c.ref(o, "committente", p);
        const auto& f = o.at("fogli");
        x.sheet_cards = f.at("schede").get<std::string>();
        x.sheet_stops = f.at("fermate").get<std::string>();
        x.sheet_dates = f.at("date").get<std::string>();
        x.sheet_breaks = c.testo(f, "interruzioni");   // versione 2, facoltativo (lo schema lo vuole insieme ai suoi titoli)
        const auto& e = o.at("codici_esterni");
        x.ext_system = e.at("sistema").get<std::string>();
        x.ext_card = e.at("tipo_scheda").get<std::string>();
        x.ext_nr = e.at("tipo_nr").get<std::string>();
        x.ext_service = e.at("tipo_servizio").get<std::string>();
        x.ext_school = e.at("tipo_scuola").get<std::string>();
        x.ext_stop = e.at("tipo_fermata").get<std::string>();
        x.ext_calendar = e.at("tipo_calendario").get<std::string>();
        const auto& k = o.at("colonne");
        CardProfile::CardColumns& s = x.card_cols;
        for (const auto& [campo, dove] : std::vector<std::pair<const char*, std::string*>>{
                 {"nr", &s.nr}, {"id", &s.id}, {"servizio", &s.service}, {"scuole", &s.schools}, {"attivazione", &s.from},
                 {"disattivazione", &s.to}, {"totali_alunni", &s.pupils}, {"individualizzato", &s.individual},
                 {"attrezzato", &s.equipped}, {"tot_giorni", &s.total_days}, {"tot_km_carico", &s.total_loaded_km},
                 {"tot_km_vuoto", &s.total_empty_km}, {"calendario", &s.calendar}, {"cadenza", &s.cadence},
                 {"nuova_modifica", &s.new_or_change}})
            *dove = k.at("schede").at(campo).get<std::string>();
        s.disabled = c.testo(k.at("schede"), "disabili");   // K-024 (versione 3), facoltativo
        s.vehicle = c.testo(k.at("schede"), "mezzo");       // K-026 (versione 4), facoltativo
        CardProfile::StopColumns& t = x.stop_cols;
        for (const auto& [campo, dove] : std::vector<std::pair<const char*, std::string*>>{
                 {"nr", &t.nr}, {"orario", &t.time}, {"punto", &t.point}, {"casa", &t.home}, {"salgono", &t.boarding},
                 {"scendono", &t.alighting}, {"km_pieni", &t.loaded_km}, {"km_vuoti", &t.empty_km}, {"accompagnatore", &t.escort}})
            *dove = k.at("fermate").at(campo).get<std::string>();
        x.date_cols.nr = k.at("date").at("nr").get<std::string>();
        x.date_cols.date = k.at("date").at("data").get<std::string>();
        if (k.contains("interruzioni")) {
            const auto& ki = k.at("interruzioni");
            x.break_cols = {ki.at("nr").get<std::string>(), ki.at("dal").get<std::string>(), ki.at("al").get<std::string>()};
        }
        for (const auto& g : o.at("giorni")) x.days.push_back({g.at("colonna").get<std::string>(), giorno_da(g.at("giorno").get<std::string>())});
        x.mark_words = parole_di(o, "segno");
        for (const auto& g : o.at("servizi"))
            x.services.push_back({g.at("testo").get<std::string>(),
                                  g.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound});
        x.schools_sep = o.at("separatore_scuole").get<std::string>();
        x.nr_sep = o.at("separatore_nr").get<std::string>();
        x.date_sep = o.at("separatore_data").get<std::string>();
        x.time_sep = o.at("separatore_ora").get<std::string>();
        for (const auto& g : o.at("cadenze"))
            x.cadences.push_back({g.at("parola").get<std::string>(),
                                  g.at("forma").get<std::string>() == "date_elencate" ? CadenceForm::ListedDates : CadenceForm::MarkedDays});
        const auto& a = o.at("accompagnatore");
        x.escort_word = a.at("parola").get<std::string>();
        x.escort_boards = parole_di(a, "sale");
        x.escort_alights = parole_di(a, "scende");
        x.new_words = parole_di(o, "nuova");
        x.change_words = parole_di(o, "modifica");
        const auto& sv = o.at("servizio");
        // K-024: dalla versione 3 il tipo (del profilo e di ogni regola) e' un dato particolare: manca solo a chi non puo' leggerlo, e
        // allora non e' noto (K-017), mai un altro tipo.
        x.kind = tipo_scheda(c, sv);
        const auto& regole = c.elenco(o, "regole_tipo");
        for (std::size_t j = 0; j < regole.size(); ++j) {
            const auto& r = regole[j];
            CardTypeRule y;
            y.code = r.at("codice").get<std::string>();
            const std::string col = r.at("colonna").get<std::string>();
            y.column = col == "servizio" ? CardRuleColumn::Service : col == "scuole" ? CardRuleColumn::Schools
                       : col == "cadenza" ? CardRuleColumn::Cadence : CardRuleColumn::Calendar;
            y.values = parole_di(r, "valori");
            if (r.contains("servizio")) y.kind = tipo_scheda(c, r.at("servizio"));
            y.src = c.src(indice(p + "/regole_tipo", j));
            x.type_rules.push_back(std::move(y));
        }
        const auto& lib = sv.at("liberta_oraria");
        x.freedom = lib.at("tipo").get<std::string>() == "libera" ? TimeFreedom::Free : TimeFreedom::Fixed;
        x.agree_threshold_min = c.intero(lib, "soglia_da_concordare_minuti");
        x.src = c.src(p);
        pk.card_profiles.push_back(std::move(x));
    }
}

void schede_servizi(const JsonDati& d, Package& pk) {
    const Conversione c("schede_servizi.json");
    const auto& v = d.at("schede");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/schede", i);
        ServiceCard x;
        x.code = o.at("codice").get<std::string>();
        x.id = o.at("id").get<std::string>();
        x.client = c.ref(o, "committente", p);
        x.profile = c.ref(o, "profilo", p);
        x.contract = c.ref(o, "contratto", p);
        const auto& versioni = o.at("versioni");
        for (std::size_t j = 0; j < versioni.size(); ++j) {
            const auto& w = versioni[j];
            const std::string pv = indice(p + "/versioni", j);
            CardVersion y;
            y.number = w.at("numero").get<int>();
            y.valid = {c.data(w.at("dal")), c.data(w.at("al"))};
            y.previous_end = c.data_opz(w, "al_prima");
            for (const auto& n : c.elenco(w, "tolte")) y.removed.push_back(n.get<int>());
            y.taken = c.data(w.at("presa_in_carico"));
            y.reference = w.at("riferimento").get<std::string>();
            const std::string modo = w.at("scelta").at("modo").get<std::string>();
            y.mode = modo == "attivazione" ? ChoiceMode::Activation : modo == "presa_in_carico" ? ChoiceMode::TakenInCharge : ChoiceMode::Date;
            const std::string da = w.at("scelta").at("da").get<std::string>();
            y.from = da == "file" ? ChoiceFrom::File : da == "scheda" ? ChoiceFrom::Card : ChoiceFrom::None;
            const auto& el = w.at("elementi");
            y.service = el.at("servizio").get<std::string>();
            y.group = el.at("gruppo").get<std::string>();
            y.trip = el.at("corsa").get<std::string>();
            y.calendar = el.at("calendario").get<std::string>();
            const auto& s = w.at("scheda");
            Card& k = y.card;
            k.nr = s.at("nr").get<std::string>();
            k.service_text = s.at("servizio").get<std::string>();
            k.direction = s.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
            k.schools = c.testi(s, "scuole");
            k.from = c.data(s.at("attivazione"));
            k.to = c.data(s.at("disattivazione"));
            k.days = c.giorni(s.at("giorni"));
            k.pupils = s.at("totali_alunni").get<int>();
            if (s.contains("individualizzato")) k.individual = s.at("individualizzato").get<bool>();   // particolare
            if (s.contains("attrezzato")) k.equipped = s.at("attrezzato").get<bool>();                 // particolare
            k.total_days = s.at("tot_giorni").get<int>();
            k.total_loaded_km = s.at("tot_km_carico").get<double>();
            k.total_empty_km = s.at("tot_km_vuoto").get<double>();
            k.calendar_word = s.at("calendario").get<std::string>();
            k.base_calendar = s.at("calendario_base").get<std::string>();
            k.cadence_word = s.at("cadenza").get<std::string>();
            k.cadence_form = s.at("forma_cadenza").get<std::string>() == "date_elencate" ? CadenceForm::ListedDates : CadenceForm::MarkedDays;
            k.is_change = s.at("nuova_modifica").get<std::string>() == "modifica";
            const auto& fermate = s.at("fermate");
            for (std::size_t q = 0; q < fermate.size(); ++q) {
                const auto& f = fermate[q];
                CardStop z;
                z.time = c.orario(f.at("orario"));
                z.place = f.at("luogo").get<std::string>();
                const std::string r = f.at("riconosciuto").get<std::string>();
                z.match = r == "scuola" ? CardStopMatch::School : r == "nome" ? CardStopMatch::Name : r == "casa" ? CardStopMatch::Home
                                                                                                    : CardStopMatch::ExternalCode;
                z.boarding = f.at("salgono").get<int>();
                z.alighting = f.at("scendono").get<int>();
                z.loaded_km = c.decimale(f, "km_pieni");
                z.empty_km = c.decimale(f, "km_vuoti");
                const std::string a = c.testo(f, "accompagnatore");
                z.escort = a == "sale" ? AssistantMove::Boards : a == "scende" ? AssistantMove::Alights : AssistantMove::None;
                z.src = c.src(indice(pv + "/scheda/fermate", q));
                k.stops.push_back(std::move(z));
            }
            for (const auto& g : c.elenco(s, "date")) k.dates.push_back(c.data(g));
            for (const auto& g : c.elenco(s, "interruzioni")) k.breaks.push_back({c.data(g.at("dal")), c.data(g.at("al"))});   // versione 2
            // K-024 (versione 3), dati particolari: il numero dei disabili e il tipo scelto (mancano a chi non puo' leggerli).
            if (s.contains("disabili")) k.disabled = s.at("disabili").get<int>();
            if (s.contains("tipo")) {
                const auto& ts = s.at("tipo");
                if (const auto kk = tipo_scheda(c, ts)) {
                    Card::ChosenKind ck;
                    ck.kind = *kk;
                    ck.from_rule = ts.at("da").get<std::string>() == "regola";
                    ck.rule = c.testo(ts, "regola");
                    k.chosen = ck;
                }
            }
            // K-026 (versione 4), dato comune: il mezzo della scheda (il testo scritto, il codice se riconosciuto, le aggiunte delle letture
            // che l'hanno completato). Manca = non scritto.
            if (s.contains("mezzo")) {
                const auto& m = s.at("mezzo");
                CardVehicle mv;
                mv.written = m.at("scritto").get<std::string>();
                if (m.contains("codice")) mv.code = m.at("codice").get<std::string>();
                for (const auto& a : c.elenco(m, "aggiunte")) {
                    CardVehicleAddition x;
                    x.date = c.data(a.at("data"));
                    x.reference = a.at("riferimento").get<std::string>();
                    const std::string cosa = a.at("cosa").get<std::string>();
                    x.text = cosa != "codice";
                    x.code = cosa != "testo";
                    if (a.contains("codice_prima")) x.previous_code = a.at("codice_prima").get<std::string>();
                    mv.additions.push_back(std::move(x));
                }
                k.vehicle = std::move(mv);
            }
            y.src = c.src(pv);
            x.versions.push_back(std::move(y));
        }
        x.src = c.src(p);
        pk.service_cards.push_back(std::move(x));
    }
    const auto& tolte = c.elenco(d, "tolte");
    for (std::size_t i = 0; i < tolte.size(); ++i) {
        const auto& o = tolte[i];
        RemovedCardVersions x;
        x.card = o.at("scheda").get<std::string>();
        x.id = o.at("id").get<std::string>();
        for (const auto& n : o.at("versioni")) x.versions.push_back(n.get<int>());
        x.reference = o.at("riferimento").get<std::string>();
        x.date = c.data(o.at("data"));
        x.src = c.src(indice("/tolte", i));
        pk.removed_cards.push_back(std::move(x));
    }
}

// --- Schede della ditta (K-029) -------------------------------------------------------------------------------------------

ManualMark segno_di(const Conversione& c, const JsonDati& o) { return ManualMark{o.at("riferimento").get<std::string>(), c.data(o.at("data"))}; }
// K-033: gli accorciamenti di un punto o di un'eccezione alla consegna (versione 3 di schede_persona.json).
std::vector<Shortening> accorciamenti_di(const Conversione& c, const JsonDati& o) {
    std::vector<Shortening> out;
    for (const auto& a : c.elenco(o, "accorciamenti")) {
        Shortening s;
        s.previous_to = c.data(a.at("al_prima"));
        s.mark = segno_di(c, a);
        s.user = a.at("utente").get<std::string>();
        out.push_back(std::move(s));
    }
    return out;
}

CompanyCardState stato_ditta(const std::string& s) {
    if (s == "mandata") return CompanyCardState::Sent;
    if (s == "accettata") return CompanyCardState::Accepted;
    if (s == "respinta") return CompanyCardState::Rejected;
    if (s == "ritirata") return CompanyCardState::Withdrawn;
    return CompanyCardState::Draft;
}

void schede_ditta(const JsonDati& d, Package& pk) {
    const Conversione c("schede_ditta.json");
    pk.has_company_cards = true;
    pk.company_cards_last_number = d.at("ultimo_numero").get<int>();
    const auto& v = d.at("schede");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/schede", i);
        ServiceCard x;
        x.origin = CardOrigin::Company;
        x.code = o.at("codice").get<std::string>();
        x.id = x.code;   // il codice fa da ID nei punti e nei giri
        x.name = c.testo(o, "nome");
        x.contract = c.ref(o, "contratto", p);
        // Il committente e' quello del contratto (contratti.json si legge prima: l'ordine dei file del pacchetto). Un contratto che non c'e'
        // lo dice il controllo dei riferimenti (K-CTR-010).
        for (const Contract& ct : pk.contracts)
            if (ct.code == x.contract.code) x.client = Ref{ct.client.code, x.contract.src};
        if (o.contains("origine")) {
            const auto& g = o.at("origine");
            CompanyCardCopy y;
            y.from_client = g.at("da").get<std::string>() == "committente";
            y.card = g.at("scheda").get<std::string>();
            y.id = c.testo(g, "id");
            y.version = g.at("versione").get<int>();
            y.mark = segno_di(c, g);
            y.user = g.at("utente").get<std::string>();
            x.copied = y;
        }
        const auto& legami = Conversione::elenco(o, "legami");
        for (std::size_t j = 0; j < legami.size(); ++j) {
            const auto& l = legami[j];
            CompanyCardLink y;
            y.card_id = l.at("scheda").get<std::string>();
            y.from = c.data_opz(l, "dal");
            y.to = c.data_opz(l, "al");
            y.known = l.at("versione_nota").get<int>();
            y.mark = segno_di(c, l);
            y.user = l.at("utente").get<std::string>();
            y.src = c.src(indice(p + "/legami", j));
            x.links.push_back(std::move(y));
        }
        const auto& scelte = Conversione::elenco(o, "scelte");
        for (std::size_t j = 0; j < scelte.size(); ++j) {
            const auto& w = scelte[j];
            CompanyCardWhich y;
            y.card_id = w.at("scheda").get<std::string>();
            y.from = c.data(w.at("dal"));
            y.company = w.at("vale").get<std::string>() == "ditta";
            y.known = w.at("versione_nota").get<int>();
            y.mark = segno_di(c, w);
            y.user = w.at("utente").get<std::string>();
            y.src = c.src(indice(p + "/scelte", j));
            x.which.push_back(std::move(y));
        }
        const auto& versioni = o.at("versioni");
        for (std::size_t j = 0; j < versioni.size(); ++j) {
            const auto& w = versioni[j];
            const std::string pv = indice(p + "/versioni", j);
            CardVersion y;
            CompanyVersion cv;
            y.number = w.at("numero").get<int>();
            cv.from_version = w.contains("da_versione") ? w.at("da_versione").get<int>() : 0;
            if (w.contains("sostituita_da")) cv.replaced_by = w.at("sostituita_da").get<int>();
            const auto& stati = w.at("stati");
            for (std::size_t q = 0; q < stati.size(); ++q) {
                const auto& e = stati[q];
                CompanyCardStateEntry z;
                z.state = stato_ditta(e.at("stato").get<std::string>());
                z.mark = segno_di(c, e);
                z.user = e.at("utente").get<std::string>();
                z.how = c.testo(e, "come");
                z.to_whom = c.testo(e, "a_chi");   // personale: manca a chi non puo' leggerlo
                z.valid_from = c.data_opz(e, "vale_dal");
                z.src = c.src(indice(pv + "/stati", q));
                cv.states.push_back(std::move(z));
            }
            for (const auto& m : Conversione::elenco(w, "modifiche")) {
                CompanyCardEdit z;
                z.mark = segno_di(c, m);
                z.user = m.at("utente").get<std::string>();
                z.what = Conversione::testi(m, "cosa");
                cv.edits.push_back(std::move(z));
            }
            // Il periodo in cui conta: solo una versione accettata con dal e al; altrimenti vuoto (non conta mai).
            y.valid = DateRange{1, 0};
            if (w.contains("dal") && w.contains("al") && !stati.empty() && stati.back().at("stato").get<std::string>() == "accettata" && !cv.replaced_by)
                y.valid = DateRange{c.data(w.at("dal")), c.data(w.at("al"))};
            else if (w.contains("dal") && w.contains("al"))
                y.valid = DateRange{c.data(w.at("dal")), c.data(w.at("al"))};   // incoerente: lo dice K-CTR-202 (variante 2)
            y.previous_end = c.data_opz(w, "al_prima");
            for (const auto& n : c.elenco(w, "tolte")) y.removed.push_back(n.get<int>());
            if (w.contains("elementi")) {
                const auto& el = w.at("elementi");
                y.service = el.at("servizio").get<std::string>();
                y.group = el.at("gruppo").get<std::string>();
                y.trip = el.at("corsa").get<std::string>();
                y.calendar = el.at("calendario").get<std::string>();
            }
            const auto& s = w.at("scheda");
            Card& k = y.card;
            k.direction = s.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
            k.service_text = c.testo(s, "momento");
            k.schools = c.testi(s, "scuole");
            k.from = c.data(s.at("attivazione"));
            k.to = c.data(s.at("disattivazione"));
            k.days = c.giorni(s.at("giorni"));
            k.base_calendar = s.at("calendario_base").get<std::string>();
            k.cadence_form = s.at("forma_cadenza").get<std::string>() == "date_elencate" ? CadenceForm::ListedDates : CadenceForm::MarkedDays;
            for (const auto& g : c.elenco(s, "date")) k.dates.push_back(c.data(g));
            for (const auto& g : c.elenco(s, "interruzioni")) k.breaks.push_back({c.data(g.at("dal")), c.data(g.at("al"))});
            if (s.contains("mezzo")) {
                CardVehicle m;
                m.code = s.at("mezzo").at("codice").get<std::string>();
                k.vehicle = m;
            }
            const auto& lib = s.at("liberta_oraria");
            cv.freedom = lib.at("tipo").get<std::string>() == "libera" ? TimeFreedom::Free : TimeFreedom::Fixed;
            cv.agree_threshold_min = c.intero(lib, "soglia_da_concordare_minuti");
            const auto& fermate = s.at("fermate");
            for (std::size_t q = 0; q < fermate.size(); ++q) {
                const auto& f = fermate[q];
                CardStop z;
                z.time = c.orario(f.at("orario"));
                z.place = f.at("luogo").get<std::string>();
                const std::string r = f.at("riconosciuto").get<std::string>();
                z.match = r == "scuola" ? CardStopMatch::School : r == "casa" ? CardStopMatch::Home : CardStopMatch::ExternalCode;
                z.boarding = f.at("salgono").get<int>();
                z.alighting = f.at("scendono").get<int>();
                z.loaded_km = c.decimale(f, "km_pieni");
                z.empty_km = c.decimale(f, "km_vuoti");
                const std::string a = c.testo(f, "accompagnatore");
                z.escort = a == "sale" ? AssistantMove::Boards : a == "scende" ? AssistantMove::Alights : AssistantMove::None;
                z.src = c.src(indice(pv + "/scheda/fermate", q));
                k.stops.push_back(std::move(z));
            }
            // I totali li calcola il programma (come la scrittura).
            double pieni = 0, vuoti = 0;
            for (const CardStop& z : k.stops) {
                k.pupils += z.boarding;
                pieni += z.loaded_km.value_or(0.0);
                vuoti += z.empty_km.value_or(0.0);
            }
            k.total_loaded_km = std::round(pieni * 1000.0) / 1000.0;
            k.total_empty_km = std::round(vuoti * 1000.0) / 1000.0;
            // Dati particolari: mancano a chi non puo' leggerli.
            if (s.contains("tipo")) {
                if (const auto kk = tipo_scheda(c, s.at("tipo"))) {
                    Card::ChosenKind ck;
                    ck.kind = *kk;
                    k.chosen = ck;
                }
            }
            if (s.contains("individualizzato")) k.individual = s.at("individualizzato").get<bool>();
            if (s.contains("attrezzato")) k.equipped = s.at("attrezzato").get<bool>();
            if (s.contains("disabili")) k.disabled = s.at("disabili").get<int>();
            y.company = std::move(cv);
            y.src = c.src(pv);
            x.versions.push_back(std::move(y));
        }
        x.src = c.src(p);
        pk.service_cards.push_back(std::move(x));
    }
    const auto& tolte = c.elenco(d, "tolte");
    for (std::size_t i = 0; i < tolte.size(); ++i) {
        const auto& o = tolte[i];
        RemovedCardVersions x;
        x.card = o.at("scheda").get<std::string>();
        x.id = x.card;
        for (const auto& n : o.at("versioni")) x.versions.push_back(n.get<int>());
        x.reference = o.at("riferimento").get<std::string>();
        x.date = c.data(o.at("data"));
        x.src = c.src(indice("/tolte", i));
        pk.removed_company_cards.push_back(std::move(x));
    }
}

// --- Registro delle linee (K-045) ------------------------------------------------------------------------------------------

LineMark segno_linea(const Conversione& c, const JsonDati& o) { return LineMark{segno_di(c, o), o.at("utente").get<std::string>()}; }
// K-048: la conferma scritta di un'interruzione, e che cosa si fa di una corsa annullata.
std::optional<LineConfirmation> conferma_di(const Conversione& c, const JsonDati& o, const char* campo) {
    const auto it = o.find(campo);
    if (it == o.end()) return std::nullopt;
    return LineConfirmation{it->at("da").get<std::string>(), c.data(it->at("data")), c.orario(it->at("ora"))};
}
CancelledChoices scelte_annullate(const JsonDati& o) {
    CancelledChoices x;
    if (const auto i = o.find("come_si_vede"); i != o.end()) x.view = *i == "tolta" ? CancelledView::Removed : CancelledView::Stays;
    if (const auto i = o.find("orario_autista"); i != o.end()) x.hours = *i == "dopo" ? CancelledHours::Later : CancelledHours::Usual;
    if (const auto i = o.find("senza_corse"); i != o.end()) x.no_trips = *i == "non_viene" ? NoTripsDay::StaysHome : NoTripsDay::Comes;
    return x;
}
LineStop fermata_linea(const Conversione& c, const JsonDati& f, const std::string& dove) {
    LineStop z;
    z.place = f.at("luogo").get<std::string>();
    z.time = c.orario(f.at("orario"));
    z.departure = c.orario_opz(f, "partenza");
    z.transit = c.vero(f, "transito");
    z.loaded_km = c.decimale(f, "km_pieni");
    z.empty_km = c.decimale(f, "km_vuoti");
    z.src = c.src(dove);
    return z;
}
std::vector<LineEdit> correzioni_linea(const Conversione& c, const JsonDati& o) {
    std::vector<LineEdit> v;
    for (const auto& x : Conversione::elenco(o, "correzioni")) {
        v.push_back({segno_linea(c, x), Conversione::testi(x, "cosa"), conferma_di(c, x, "conferma_di_prima"), {}});
        for (const auto& f : Conversione::elenco(x, "fermate_di_prima")) v.back().previous_stops.push_back(fermata_linea(c, f, ""));   // versione 4 (K-049)
    }
    return v;
}

// Quello che la corsa fa, in una versione o in una deviazione (pv: la sua posizione).
void contenuto_linea(const Conversione& c, const JsonDati& w, const std::string& pv, LineTripBody& y) {
    const auto punto = [&](const JsonDati& q, const char* k) -> std::optional<LinePoint> {
        if (!q.contains(k)) return std::nullopt;
        return LinePoint{q.at(k).at("luogo").get<std::string>(), c.intero(q.at(k), "volta").value_or(0)};
    };
    const auto& pezzi = w.at("linee");
    for (std::size_t q = 0; q < pezzi.size(); ++q) {
        const std::string pq = indice(pv + "/linee", q);
        y.lines.push_back({c.ref(pezzi[q], "linea", pq), punto(pezzi[q], "da"), punto(pezzi[q], "a"), c.src(pq)});
    }
    const auto& fermate = w.at("fermate");
    for (std::size_t q = 0; q < fermate.size(); ++q) {
        y.stops.push_back(fermata_linea(c, fermate[q], indice(pv + "/fermate", q)));
    }
    if (w.contains("km_totali")) {
        y.total_loaded_km = c.decimale(w.at("km_totali"), "pieni");
        y.total_empty_km = c.decimale(w.at("km_totali"), "vuoti");
    }
    const auto& coinc = c.elenco(w, "coincidenze");
    for (std::size_t q = 0; q < coinc.size(); ++q) {
        const std::string pc = indice(pv + "/coincidenze", q);
        y.connections.push_back({c.ref(coinc[q], "luogo", pc), coinc[q].at("servizio_esterno").get<std::string>(),
                                 c.orario(coinc[q].at("orario")),
                                 coinc[q].at("tipo").get<std::string>() == "aspettare_arrivo" ? ConnectionKind::WaitArrival
                                                                                              : ConnectionKind::GuaranteeDeparture,
                                 c.src(pc)});
    }
    y.display_text = c.testo(w, "testo_esposto");
    y.note = c.testo(w, "nota");
    y.trip = w.at("elementi").at("corsa").get<std::string>();
    y.calendar = w.at("elementi").at("calendario").get<std::string>();
    y.src = c.src(pv);
}

void linee(const JsonDati& d, Package& pk) {
    const Conversione c("linee.json");
    LineRegister& r = pk.line_register;
    r.present = true;
    r.last_line = d.at("ultimo_numero_linea").get<int>();
    r.last_trip = d.at("ultimo_numero_corsa").get<int>();
    const auto& lotti = c.elenco(d, "lotti");
    for (std::size_t i = 0; i < lotti.size(); ++i) {
        const auto& o = lotti[i];
        const std::string p = indice("/lotti", i);
        LineLot x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.contract = c.ref(o, "contratto", p);
        x.note = c.testo(o, "nota");
        x.mark = segno_linea(c, o.at("scritta"));
        x.edits = correzioni_linea(c, o);
        x.src = c.src(p);
        r.lots.push_back(std::move(x));
    }
    const auto& linee = d.at("linee");
    for (std::size_t i = 0; i < linee.size(); ++i) {
        const auto& o = linee[i];
        const std::string p = indice("/linee", i);
        ServiceLine x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.contract = c.ref(o, "contratto", p);
        x.lot = c.ref_opz(o, "lotto", p);
        x.external = c.esterni(o);
        x.mark = segno_linea(c, o.at("scritta"));
        x.edits = correzioni_linea(c, o);
        if (o.contains("fine")) {
            const auto& f = o.at("fine");
            x.end = LineEnd{c.data(f.at("dal")), f.at("decisa_da").get<std::string>() == "azienda" ? LineEndBy::Company : LineEndBy::Client,
                            segno_linea(c, f)};
        }
        if (o.contains("elementi")) {
            const auto& e = o.at("elementi");
            x.service = e.at("servizio").get<std::string>();
            x.group = e.at("gruppo").get<std::string>();
            x.calendar = e.at("calendario").get<std::string>();
        }
        x.src = c.src(p);
        r.lines.push_back(std::move(x));
    }
    const auto& corse = d.at("corse");
    for (std::size_t i = 0; i < corse.size(); ++i) {
        const auto& o = corse[i];
        const std::string p = indice("/corse", i);
        LineTrip x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.external = c.esterni(o);
        x.mark = segno_linea(c, o.at("scritta"));
        x.edits = correzioni_linea(c, o);
        const auto& versioni = o.at("versioni");
        for (std::size_t j = 0; j < versioni.size(); ++j) {
            const auto& w = versioni[j];
            const std::string pv = indice(p + "/versioni", j);
            LineTripVersion y;
            y.number = w.at("numero").get<int>();
            y.valid = DateRange{c.data(w.at("dal")), c.data(w.at("al"))};
            y.mark = segno_linea(c, w.at("scritta"));
            y.edits = correzioni_linea(c, w);
            if (w.contains("accorcia")) {
                const auto& a = w.at("accorcia");
                y.shortens = LineShortened{a.at("versione").get<int>(), c.data(a.at("al_prima")), c.data(a.at("al")), c.data_opz(a, "fine_annullabile")};
            }
            y.before_line_end = c.data_opz(w, "al_prima_della_fine");
            y.base = w.at("calendario_base").get<std::string>();
            y.days = c.giorni(w.at("giorni"));
            contenuto_linea(c, w, pv, y);
            x.versions.push_back(std::move(y));
        }
        // I cambi temporanei (K-046, versione 2).
        const auto& deviazioni = c.elenco(o, "deviazioni");
        for (std::size_t j = 0; j < deviazioni.size(); ++j) {
            const auto& w = deviazioni[j];
            LineDeviation y;
            y.number = w.at("numero").get<int>();
            y.version = w.at("versione").get<int>();
            y.from = c.data(w.at("dal"));
            y.to = c.data_opz(w, "al");
            if (w.contains("giorni")) y.days = c.giorni(w.at("giorni"));
            y.reason = c.testo(w, "motivo");
            y.mark = segno_linea(c, w.at("scritta"));
            y.edits = correzioni_linea(c, w);
            contenuto_linea(c, w, indice(p + "/deviazioni", j), y);
            x.deviations.push_back(std::move(y));
        }
        const auto& interruzioni = c.elenco(o, "interruzioni");
        for (std::size_t j = 0; j < interruzioni.size(); ++j) {
            const auto& w = interruzioni[j];
            const std::string da = w.at("decisa_da").get<std::string>();
            LineInterruption y;
            y.from = c.data(w.at("dal"));
            y.to = c.data_opz(w, "al");
            y.by = da == "azienda" ? LineStopBy::Company : da == "causa_esterna" ? LineStopBy::External : LineStopBy::Client;
            y.reason = c.testo(w, "motivo");
            y.mark = segno_linea(c, w.at("scritta"));
            y.edits = correzioni_linea(c, w);
            y.confirmation = conferma_di(c, w, "conferma");   // versione 3 (K-048)
            y.choices = scelte_annullate(w);
            if (const auto r = w.find("da_riorganizzare"); r != w.end()) y.to_reorganize = ManualMark{r->at("riferimento").get<std::string>(), c.data(r->at("data"))};
            y.src = c.src(indice(p + "/interruzioni", j));
            x.interruptions.push_back(std::move(y));
        }
        const auto& date = c.elenco(o, "date_aggiunte");
        for (std::size_t j = 0; j < date.size(); ++j)
            x.extra_days.push_back({c.data(date[j].at("data")), c.testo(date[j], "motivo"), segno_linea(c, date[j].at("scritta")), c.src(indice(p + "/date_aggiunte", j))});
        x.src = c.src(p);
        r.trips.push_back(std::move(x));
    }
    for (const auto& o : c.elenco(d, "tolte")) {
        RemovedLine x;
        x.code = o.at("elemento").get<std::string>();
        for (const auto& n : c.elenco(o, "versioni")) x.versions.push_back(n.get<int>());
        for (const auto& n : c.elenco(o, "deviazioni")) x.deviations.push_back(n.get<int>());
        for (const auto& g : c.elenco(o, "interruzioni")) x.interruptions.push_back(c.data(g));
        for (const auto& g : c.elenco(o, "date_aggiunte")) x.extra_days.push_back(c.data(g));
        x.mark = segno_linea(c, o);
        r.removed.push_back(std::move(x));
    }
}

// --- Stradari delle aziende (K-027) ----------------------------------------------------------------------------------------

void stradari(const JsonDati& d, Package& pk) {
    const Conversione c("stradari.json");
    const auto& v = d.at("stradari");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/stradari", i);
        StreetTable t;
        t.company = c.ref(o, "azienda", p);
        const auto& righe = o.at("righe");
        for (std::size_t j = 0; j < righe.size(); ++j) {
            const auto& r = righe[j];
            const std::string pr = indice(p + "/righe", j);
            StreetRow x;
            x.town = r.at("comune").get<std::string>();
            x.hamlet = c.testo(r, "frazione");
            x.street = r.at("via").get<std::string>();
            if (r.contains("civici")) {
                const auto& n = r.at("civici");
                x.number_from = n.at("dal").get<int>();
                x.number_to = n.at("al").get<int>();
                const std::string lato = c.testo(n, "lato");
                x.side = lato == "pari" ? StreetSide::Even : lato == "dispari" ? StreetSide::Odd : StreetSide::All;
            }
            x.school = c.ref_opz(r, "scuola", pr);
            if (r.contains("grado")) x.grade = valore_di(kGradi, r.at("grado").get<std::string>());
            x.point = c.ref(r, "punto", pr);
            x.src = c.src(pr);
            t.rows.push_back(std::move(x));
        }
        t.src = c.src(p);
        pk.street_tables.push_back(std::move(t));
    }
}

// --- Giri delle schede: limiti dei posti e scelte dell'azienda (K-028) ----------------------------------------------------------

GiroRef giro_di(const JsonDati& g, const std::string& p, const Conversione& c) {
    GiroRef x;
    x.card_id = g.at("scheda").get<std::string>();
    x.giro = g.at("giro").get<int>();
    x.version = g.at("versione").get<int>();
    x.giri = g.at("giri").get<int>();
    x.src = c.src(p);
    return x;
}

void preavvisi(const JsonDati& d, Package& pk) {   // K-048
    const Conversione c("preavvisi.json");
    NoticeRegister& r = pk.notices;
    r.present = true;
    r.last = d.at("ultimo_numero").get<int>();
    const auto& v = d.at("preavvisi");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/preavvisi", i);
        TripNotice x;
        x.number = o.at("numero").get<int>();
        x.trips = riferimenti(o, "corse", p, c);
        x.lines = riferimenti(o, "linee", p, c);
        x.lot = c.ref_opz(o, "lotto", p);
        x.company = c.ref_opz(o, "azienda", p);
        x.valid = {c.data(o.at("dal")), c.data(o.at("al"))};
        x.reason = c.testo(o, "motivo");
        x.mark = segno_linea(c, o.at("scritta"));
        x.edits = correzioni_linea(c, o);
        x.src = c.src(p);
        r.notices.push_back(std::move(x));
    }
    for (const auto& o : c.elenco(d, "tolti")) r.removed.push_back({o.at("numero").get<int>(), segno_linea(c, o)});
}

void giri(const JsonDati& d, Package& pk) {
    const Conversione c("giri.json");
    const auto& limiti = Conversione::elenco(d, "limiti");
    for (std::size_t i = 0; i < limiti.size(); ++i) {
        const auto& o = limiti[i];
        const std::string p = indice("/limiti", i);
        SeatLimit x;
        if (o.contains("mezzo")) {
            x.level = SeatLimitLevel::Vehicle;
            x.vehicle = c.ref(o, "mezzo", p);
        } else if (o.contains("servizio")) {
            x.level = SeatLimitLevel::Service;
            x.client = c.ref(o.at("servizio"), "committente", p + "/servizio");
            x.service_number = o.at("servizio").at("numero").get<std::string>();
        } else {
            x.level = SeatLimitLevel::Giro;
            x.giro = giro_di(o.at("giro"), p + "/giro", c);
        }
        x.seats = o.at("posti").get<int>();
        x.from = c.data(o.at("dal"));
        x.to = c.data_opz(o, "al");
        x.mark = ManualMark{o.at("riferimento").get<std::string>(), c.data(o.at("data"))};
        x.note = c.testo(o, "nota");
        x.src = c.src(p);
        pk.seat_limits.push_back(std::move(x));
    }
    const auto& scelte = Conversione::elenco(d, "scelte");
    for (std::size_t i = 0; i < scelte.size(); ++i) {
        const auto& o = scelte[i];
        const std::string p = indice("/scelte", i);
        GiroChoice x;
        x.giro = giro_di(o.at("giro"), p + "/giro", c);
        const std::string s = o.at("strada").get<std::string>();
        x.way = s == "secondo_giro" ? GiroWay::SecondGiro : s == "mezzo_piu_grande" ? GiroWay::BiggerVehicle : GiroWay::AllBoard;
        x.vehicle = c.ref_opz(o, "mezzo", p);
        x.from = c.data(o.at("dal"));
        x.to = c.data_opz(o, "al");
        x.mark = ManualMark{o.at("riferimento").get<std::string>(), c.data(o.at("data"))};
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(p);
        pk.giro_choices.push_back(std::move(x));
    }
}

// --- Schede persona (K-031) -----------------------------------------------------------------------------------------------

// Lo schema ammette solo i sette nomi dei giorni: un nome che il nucleo non riconosce e' un errore interno, mai un giorno a caso.
Weekday giorno_persona(const JsonDati& v) {
    const std::optional<Weekday> g = person_weekday_from(v.get<std::string>());
    if (!g) throw std::logic_error("giorno delle schede persona non previsto dallo schema");
    return *g;
}

std::optional<EscortBy> accompagnatore_di(const JsonDati& o, const char* k) {
    if (!o.contains(k)) return std::nullopt;
    const std::string t = o.at(k).get<std::string>();
    if (t == "committente") return EscortBy::Client;
    if (t == "famiglia") return EscortBy::Family;
    if (t == "centro") return EscortBy::Center;
    if (t == "azienda") return EscortBy::Company;
    return EscortBy::Other;
}

void profili_schede_persona(const JsonDati& d, Package& pk) {
    const Conversione c("profili_schede_persona.json");
    const auto& v = d.at("profili");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& o = v[i];
        const std::string p = indice("/profili", i);
        PersonProfile x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");
        x.client = c.ref(o, "committente", p);
        x.sheet = o.at("foglio").get<std::string>();
        x.title_rows = o.at("righe_titoli").get<int>();
        if (o.contains("codici_esterni")) {
            const auto& e = o.at("codici_esterni");
            x.ext_system = c.testo(e, "sistema");
            x.ext_school = c.testo(e, "tipo_scuola");
            x.ext_place = c.testo(e, "tipo_luogo");
        }
        const auto& k = o.at("colonne");
        PersonProfile::Columns& col = x.cols;
        col.number = c.testo(k, "numero");
        col.year = c.testo(k, "anno");
        col.from = c.testo(k, "dal");
        col.to = c.testo(k, "al");
        col.person = c.testo(k, "persona");
        col.departure = c.testo(k, "partenza");
        col.arrival = c.testo(k, "arrivo");
        col.equipped = c.testo(k, "attrezzato");
        col.escort = c.testo(k, "accompagnatore");
        col.renew = c.testo(k, "rinnovo");
        col.companies = c.testo(k, "ditte");
        for (const auto& [campo, dove] : {std::make_pair("indirizzo_partenza", &x.departure_address), std::make_pair("indirizzo_arrivo", &x.arrival_address)})
            if (o.contains(campo)) {
                const auto& a = o.at(campo);
                *dove = PersonProfileAddress{c.testo(a, "via"), c.testo(a, "via2"), c.testo(a, "citta"), c.testo(a, "valle")};
            }
        for (const auto& g : o.at("giorni")) x.days.push_back(PersonProfileDay{g.at("titolo").get<std::string>(), giorno_persona(g.at("giorno"))});
        x.time_arrival = c.testo(o, "ora_arrivo");
        x.time_departure = c.testo(o, "ora_partenza");
        if (o.contains("separatore_ora")) x.time_sep = o.at("separatore_ora").get<std::string>();
        x.fake_date = c.data_opz(o, "data_finta");
        if (o.contains("separatore_data")) x.date_sep = o.at("separatore_data").get<std::string>();
        if (o.contains("anno")) {
            const auto& a = o.at("anno");
            x.year_form = a.at("forma").get<std::string>() == "un_anno" ? PersonYearForm::OneYear : PersonYearForm::TwoYears;
            x.year_sep = c.testo(a, "separatore");
        }
        x.true_words = c.testi(o, "parole_vero");
        x.false_words = c.testi(o, "parole_falso");
        x.home_words = c.testi(o, "parole_casa");
        x.escort_by = accompagnatore_di(o, "accompagnatore_di");
        if (o.contains("separatore_ditte")) x.companies_sep = o.at("separatore_ditte").get<std::string>();
        x.without_companies = o.at("senza_ditte").get<std::string>() == "nostra" ? TripWho::Ours : TripWho::Undecided;
        for (const auto& t : c.elenco(o, "ditte")) x.companies.push_back(PersonProfileCompany{t.at("testo").get<std::string>(), t.at("azienda").get<std::string>()});
        if (o.contains("tipo")) x.kind = tipo_scheda(c, o.at("tipo"));   // particolare: manca a chi non puo' leggerlo
        x.src = c.src(p);
        pk.person_profiles.push_back(std::move(x));
    }
}

PersonSide lato_persona(const JsonDati& o) {
    PersonSide s;
    const std::string tipo = o.at("tipo").get<std::string>();
    s.kind = tipo == "luogo" ? PersonSideKind::Place : tipo == "testo" ? PersonSideKind::Text : PersonSideKind::Home;
    s.place = Conversione::testo(o, "luogo");
    const std::string r = Conversione::testo(o, "riconosciuto");
    s.match = r == "scuola" ? PersonPlaceMatch::School : r == "codice_esterno" ? PersonPlaceMatch::ExternalCode : r == "nome" ? PersonPlaceMatch::Name : PersonPlaceMatch::Code;
    s.text = Conversione::testo(o, "testo");   // personale: manca a chi non puo' leggerlo
    if (o.contains("indirizzo")) {
        const auto& a = o.at("indirizzo");
        s.address = PersonAddress{Conversione::testo(a, "via"), Conversione::testo(a, "via2"), Conversione::testo(a, "citta"), Conversione::testo(a, "valle")};
    }
    return s;
}

PersonWho chi_persona(const JsonDati& o, const char* campo) {
    PersonWho w;
    const std::string fa = o.at(campo).get<std::string>();
    w.who = fa == "nostra" ? TripWho::Ours : fa == "altra" ? TripWho::Other : TripWho::Undecided;
    w.company = Conversione::testo(o, "azienda");
    w.other = Conversione::testo(o, "nome");
    return w;
}

void schede_persona(const JsonDati& d, Package& pk) {
    const Conversione c("schede_persona.json");
    pk.has_person_cards = true;
    pk.persons_last_number = d.at("persone_ultimo_numero").get<int>();
    pk.person_cards_last_number = d.at("schede_ultimo_numero").get<int>();
    const auto& persone = d.at("persone");
    for (std::size_t i = 0; i < persone.size(); ++i) {
        const auto& o = persone[i];
        TransportedPerson x;
        x.code = o.at("codice").get<std::string>();
        x.name = c.testo(o, "nome");   // personale e legato: manca a chi non puo' leggerlo
        if (o.contains("unita_a")) x.merged_into = o.at("unita_a").get<std::string>();
        const auto& n = o.at("nata");
        x.from_file = n.at("da").get<std::string>() == "file";
        x.mark = segno_di(c, n);
        x.user = n.at("utente").get<std::string>();
        x.src = c.src(indice("/persone", i));
        pk.transported.push_back(std::move(x));
    }
    const auto& decisioni = c.elenco(d, "decisioni");
    for (std::size_t i = 0; i < decisioni.size(); ++i) {
        const auto& o = decisioni[i];
        PersonDecision x;
        x.person = o.at("persona").get<std::string>();
        x.other = o.at("altra").get<std::string>();
        x.same = o.at("stessa").get<bool>();
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/decisioni", i));
        pk.person_decisions.push_back(std::move(x));
    }
    const auto& schede = d.at("schede");
    for (std::size_t i = 0; i < schede.size(); ++i) {
        const auto& o = schede[i];
        const std::string p = indice("/schede", i);
        PersonCard x;
        x.code = o.at("codice").get<std::string>();
        x.client = c.ref(o, "committente", p);
        x.contract = c.ref(o, "contratto", p);
        if (o.contains("profilo")) x.profile = c.ref(o, "profilo", p);
        x.number = c.testo(o, "numero");
        x.year = c.intero(o, "anno").value_or(0);
        x.person = o.at("persona").get<std::string>();
        const auto& versioni = o.at("versioni");
        for (std::size_t j = 0; j < versioni.size(); ++j) {
            const auto& w = versioni[j];
            PersonCardVersion y;
            y.number = w.at("numero").get<int>();
            y.valid = DateRange{c.data(w.at("dal")), c.data(w.at("al"))};
            y.previous_end = c.data_opz(w, "al_prima");
            for (const auto& n : c.elenco(w, "tolte")) y.removed.push_back(n.get<int>());
            y.origin = w.at("origine").get<std::string>() == "a_mano" ? PersonVersionOrigin::Manual : PersonVersionOrigin::File;
            const std::string scelta = w.at("scelta").get<std::string>();
            y.mode = scelta == "presa_in_carico" ? ChoiceMode::TakenInCharge : scelta == "data" ? ChoiceMode::Date : ChoiceMode::Activation;
            const std::string da = w.at("scelta_da").get<std::string>();
            y.from = da == "file" ? ChoiceFrom::File : da == "scheda" ? ChoiceFrom::Card : ChoiceFrom::None;
            y.taken = c.data(w.at("data"));
            y.reference = w.at("riferimento").get<std::string>();
            y.user = w.at("utente").get<std::string>();
            const auto& s = w.at("scheda");
            PersonCardContent& k = y.content;
            k.period = DateRange{c.data(s.at("dal")), c.data(s.at("al"))};
            if (s.contains("rinnovo")) k.renew = s.at("rinnovo").get<bool>();
            k.direction = s.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
            k.departure = lato_persona(s.at("partenza"));
            k.arrival = lato_persona(s.at("arrivo"));
            for (const auto& g : s.at("giorni"))
                k.days.push_back(PersonDayTimes{giorno_persona(g.at("giorno")), c.orario_opz(g, "arrivo"), c.orario_opz(g, "partenza")});
            for (const auto& t : c.elenco(s, "ditte")) {
                PersonCompany pc;
                pc.text = t.at("testo").get<std::string>();
                if (t.contains("azienda")) pc.company = t.at("azienda").get<std::string>();
                k.companies.push_back(std::move(pc));
            }
            k.who = chi_persona(s.at("chi"), "fa");
            // Dati particolari: mancano a chi non puo' leggerli (o non sono scritti).
            if (s.contains("attrezzato")) k.equipped = s.at("attrezzato").get<bool>();
            if (s.contains("accompagnatore")) k.escort = s.at("accompagnatore").get<bool>();
            k.escort_by = accompagnatore_di(s, "accompagnatore_di");
            if (s.contains("tipo")) k.kind = tipo_scheda(c, s.at("tipo"));
            y.src = c.src(indice(p + "/versioni", j));
            x.versions.push_back(std::move(y));
        }
        const auto& orari = c.elenco(o, "orari");
        for (std::size_t j = 0; j < orari.size(); ++j) {
            const auto& w = orari[j];
            PersonTimeChoice y;
            y.day = giorno_persona(w.at("giorno"));
            y.from = c.data(w.at("dal"));
            const std::string st = w.at("stato").get<std::string>();
            y.state = st == "confermato" ? PersonTimeState::Confirmed : st == "cambiato" ? PersonTimeState::Changed : PersonTimeState::Provisional;
            y.time = c.orario_opz(w, "orario");
            y.client_time = c.orario_opz(w, "orario_committente");
            y.mark = segno_di(c, w);
            y.user = w.at("utente").get<std::string>();
            y.src = c.src(indice(p + "/orari", j));
            x.times.push_back(std::move(y));
        }
        const auto& chi = c.elenco(o, "chi_fa");
        for (std::size_t j = 0; j < chi.size(); ++j) {
            const auto& w = chi[j];
            PersonWhoChoice y;
            y.day = giorno_persona(w.at("giorno"));
            y.from = c.data(w.at("dal"));
            y.who = chi_persona(w, "fa");
            y.client_companies = c.testi(w, "ditte_committente");
            y.mark = segno_di(c, w);
            y.user = w.at("utente").get<std::string>();
            y.src = c.src(indice(p + "/chi_fa", j));
            x.who.push_back(std::move(y));
        }
        // K-037 (versione 5): i visti sull'ora. Il motivo e' particolare: manca a chi non puo' leggerlo (reason_known, in leggi_file).
        const auto& visti = c.elenco(o, "visti_ora");
        for (std::size_t j = 0; j < visti.size(); ++j) {
            const auto& w = visti[j];
            PersonTimeSeen y;
            y.day = giorno_persona(w.at("giorno"));
            y.from = c.data(w.at("dal"));
            y.card_id = w.at("scheda_servizio").get<std::string>();
            y.place = w.at("luogo").get<std::string>();
            y.occurrence = w.at("volta").get<int>();
            y.card_time = c.orario(w.at("ora_scheda"));
            y.company_time = c.orario(w.at("orario_ditta"));
            if (w.contains("motivo")) y.reason = w.at("motivo").get<std::string>();
            y.mark = segno_di(c, w);
            y.user = w.at("utente").get<std::string>();
            y.src = c.src(indice(p + "/visti_ora", j));
            x.times_seen.push_back(std::move(y));
        }
        x.src = c.src(p);
        pk.person_cards.push_back(std::move(x));
    }
    const auto& sosp = c.elenco(d, "sospensioni");
    for (std::size_t i = 0; i < sosp.size(); ++i) {
        const auto& o = sosp[i];
        PersonSuspension x;
        const std::string per = o.at("per").get<std::string>();
        x.target = per == "persona" ? SuspensionTarget::Person : per == "luogo" ? SuspensionTarget::Place : SuspensionTarget::Card;
        x.code = o.at("codice").get<std::string>();
        x.range = DateRange{c.data(o.at("dal")), c.data(o.at("al"))};
        const std::string m = o.at("motivo").get<std::string>();
        x.reason = m == "chiusura" ? SuspensionReason::Closure : m == "assenza" ? SuspensionReason::Absence : SuspensionReason::Other;
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/sospensioni", i));
        pk.person_suspensions.push_back(std::move(x));
    }
    // Le consegne sono un dato particolare: a chi non puo' leggerle restano solo le voci vuote (si contano, known falso).
    const auto& consegne = c.elenco(d, "consegne");
    for (std::size_t i = 0; i < consegne.size(); ++i) {
        const auto& o = consegne[i];
        DeliveryException x;
        x.src = c.src(indice("/consegne", i));
        if (!o.contains("persona") || !o.contains("dal") || !o.contains("al") || !o.contains("verso")) {
            x.known = false;
            pk.deliveries.push_back(std::move(x));
            continue;
        }
        x.person = o.at("persona").get<std::string>();
        x.direction = o.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
        x.home = o.contains("casa");
        x.place = c.testo(o, "luogo");
        x.document = c.testo(o, "documento");
        x.authorized_by = c.testo(o, "autorizzata_da");   // personale tra i legati: manca a chi non ha i due permessi
        x.range = DateRange{c.data(o.at("dal")), c.data(o.at("al"))};
        if (o.contains("giorni")) {   // versione 3 (K-033)
            Weekdays g;
            for (const auto& y : o.at("giorni")) g.add(giorno_persona(y));
            x.days = g;
        }
        x.point = c.testo(o, "punto");
        x.shortened = accorciamenti_di(c, o);
        x.mark = ManualMark{c.testo(o, "riferimento"), o.contains("data") ? c.data(o.at("data")) : 0};
        x.user = c.testo(o, "utente");
        pk.deliveries.push_back(std::move(x));
    }
    // Le deroghe (versione 2, K-032) sono un dato particolare come le consegne: a chi non puo' leggerle restano le voci vuote.
    const auto& deroghe = c.elenco(d, "deroghe");
    for (std::size_t i = 0; i < deroghe.size(); ++i) {
        const auto& o = deroghe[i];
        PersonDerogation x;
        x.src = c.src(indice("/deroghe", i));
        if (!o.contains("scheda") || !o.contains("giorni") || !o.contains("dal") || !o.contains("al") || !o.contains("dalle") || !o.contains("alle")) {
            x.known = false;
            pk.person_derogations.push_back(std::move(x));
            continue;
        }
        x.card = o.at("scheda").get<std::string>();
        for (const auto& g : o.at("giorni")) x.days.add(giorno_persona(g));
        x.range = DateRange{c.data(o.at("dal")), c.data(o.at("al"))};
        x.from_time = c.orario(o.at("dalle"));
        x.to_time = c.orario(o.at("alle"));
        x.reason = c.testo(o, "motivo");
        x.authorized_by = c.testo(o, "autorizzata_da");   // personale tra i legati: manca a chi non ha i due permessi
        x.mark = ManualMark{c.testo(o, "riferimento"), o.contains("data") ? c.data(o.at("data")) : 0};
        x.user = c.testo(o, "utente");
        pk.person_derogations.push_back(std::move(x));
    }
    // K-033 (versione 3): la storia delle case, i punti fuori casa, le correzioni degli indirizzi e gli indirizzi del file visti.
    pk.points_last_number = c.intero(d, "punti_ultimo_numero").value_or(0);
    const auto& case_ = c.elenco(d, "case");
    for (std::size_t i = 0; i < case_.size(); ++i) {
        const auto& o = case_[i];
        PersonHome x;
        x.person = o.at("persona").get<std::string>();
        x.from = c.data(o.at("dal"));
        if (o.contains("casa")) x.home = o.at("casa").get<std::string>();
        x.also_for = c.testi(o, "anche_per");
        if (o.contains("sostituita")) x.replaced = segno_di(c, o.at("sostituita"));
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/case", i));
        pk.person_homes.push_back(std::move(x));
    }
    // Il documento del punto e' un dato particolare sempre scritto (anche "nessuno"): se manca, l'utente non puo' leggerlo.
    const auto& punti = c.elenco(d, "punti");
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const auto& o = punti[i];
        PersonPoint x;
        x.code = o.at("codice").get<std::string>();
        x.person = o.at("persona").get<std::string>();
        x.direction = o.at("verso").get<std::string>() == "ritorno" ? Direction::Return : Direction::Outbound;
        if (o.contains("giorni")) {
            Weekdays g;
            for (const auto& y : o.at("giorni")) g.add(giorno_persona(y));
            x.days = g;
        }
        x.range = DateRange{c.data(o.at("dal")), c.data(o.at("al"))};
        x.place = o.at("luogo").get<std::string>();
        if (!o.contains("documento")) {
            x.document_known = false;
        } else {
            const auto& doc = o.at("documento");
            x.document = c.testo(doc, "testo");
            x.authorized_by = c.testo(doc, "autorizzata_da");   // personale tra i legati: manca a chi non ha i due permessi
            x.has_document = !c.vero(doc, "nessuno") && (doc.contains("testo") || doc.contains("autorizzata_da"));
        }
        x.shortened = accorciamenti_di(c, o);
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/punti", i));
        pk.person_points.push_back(std::move(x));
    }
    const auto& scritti = c.elenco(d, "indirizzi_scritti");
    for (std::size_t i = 0; i < scritti.size(); ++i) {
        const auto& o = scritti[i];
        AddressWritten x;
        x.home = o.at("casa").get<std::string>();
        x.fields = c.testi(o, "campi");
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/indirizzi_scritti", i));
        pk.addresses_written.push_back(std::move(x));
    }
    const auto& visti = c.elenco(d, "indirizzi_visti");
    for (std::size_t i = 0; i < visti.size(); ++i) {
        const auto& o = visti[i];
        AddressSeen x;
        x.card = o.at("scheda").get<std::string>();
        x.version = o.at("versione").get<int>();
        x.home = o.at("casa").get<std::string>();
        x.mark = segno_di(c, o);
        x.user = o.at("utente").get<std::string>();
        x.src = c.src(indice("/indirizzi_visti", i));
        pk.addresses_seen.push_back(std::move(x));
    }
    // K-034 (versione 4): i legami delle schede persona con le schede servizio. Data e riferimento dei segni (sostituita, tolta,
    // accorciamenti) possono mancare in un file scritto a mano: li guarda K-CTR-214 variante 15.
    const auto segno_legame = [&](const JsonDati& o) {
        LinkMark m;
        m.date = c.data_opz(o, "data");
        m.reference = c.testo(o, "riferimento");
        m.user = c.testo(o, "utente");
        return m;
    };
    const auto passaggio = [](const JsonDati& o) { return LinkPassage{o.at("luogo").get<std::string>(), o.at("volta").get<int>()}; };
    const auto& legami = c.elenco(d, "legami");
    for (std::size_t i = 0; i < legami.size(); ++i) {
        const auto& o = legami[i];
        const std::string pl = indice("/legami", i);
        PersonLinks x;
        x.card = o.at("scheda").get<std::string>();
        const auto& storia = o.at("storia");
        for (std::size_t j = 0; j < storia.size(); ++j) {
            const auto& e = storia[j];
            const std::string pe = indice(pl + "/storia", j);
            PersonLinkEntry y;
            y.from = c.data(e.at("dal"));
            y.to = c.data_opz(e, "al");
            y.origin = e.at("origine").get<std::string>() == "proposta" ? LinkOrigin::Proposal : LinkOrigin::Manual;
            y.mark = segno_di(c, e);
            y.user = e.at("utente").get<std::string>();
            const auto& regole = e.at("regole");
            for (std::size_t k = 0; k < regole.size(); ++k) {
                const auto& r = regole[k];
                PersonLinkRule z;
                if (r.contains("giorni")) z.days = c.giorni(r.at("giorni"));
                z.card_id = r.at("scheda_servizio").get<std::string>();
                z.version = r.at("versione").get<int>();
                z.board = passaggio(r.at("sale"));
                z.alight = passaggio(r.at("scende"));
                // K-038 (versione 6): il completamento della regola, la scheda B o l'altra ditta (insieme: K-CTR-214 variante 15).
                if (r.contains("scheda_b")) {
                    const auto& b = r.at("scheda_b");
                    LinkPartB y;
                    y.card_id = b.at("scheda_servizio").get<std::string>();
                    y.version = b.at("versione").get<int>();
                    y.board = passaggio(b.at("sale"));
                    y.alight = passaggio(b.at("scende"));
                    z.part_b = std::move(y);
                }
                if (r.contains("altra_ditta")) {
                    LinkOtherCompany y;
                    if (r.at("altra_ditta").contains("azienda")) y.company = r.at("altra_ditta").at("azienda").get<std::string>();
                    z.other_company = std::move(y);
                }
                z.src = c.src(indice(pe + "/regole", k));
                y.rules.push_back(std::move(z));
            }
            if (e.contains("sostituita")) y.replaced = segno_legame(e.at("sostituita"));
            if (e.contains("tolta")) y.removed = segno_legame(e.at("tolta"));
            for (const auto& a : c.elenco(e, "accorciamenti")) y.shortened.push_back(LinkShortening{c.data_opz(a, "al_prima"), segno_legame(a)});
            y.src = c.src(pe);
            x.history.push_back(std::move(y));
        }
        x.src = c.src(pl);
        pk.person_links.push_back(std::move(x));
    }
    const auto& tolte = c.elenco(d, "tolte");
    for (std::size_t i = 0; i < tolte.size(); ++i) {
        const auto& o = tolte[i];
        RemovedPersonCardVersions x;
        x.card = o.at("scheda").get<std::string>();
        for (const auto& n : o.at("versioni")) x.versions.push_back(n.get<int>());
        x.reference = o.at("riferimento").get<std::string>();
        x.date = c.data(o.at("data"));
        x.src = c.src(indice("/tolte", i));
        pk.removed_person_cards.push_back(std::move(x));
    }
    // K-040 (versione 7): i luoghi ricordati delle schede utente, solo codici.
    for (const auto& x : c.elenco(d, "luoghi_ricordati")) pk.remembered_places.push_back(x.get<std::string>());
}

void converti(const std::string& file, const JsonDati& d, Package& pk) {
    using Funzione = void (*)(const JsonDati&, Package&);
    static const std::vector<std::pair<const char*, Funzione>> conversioni = {
        {"pacchetto.json", manifesto}, {"aziende.json", aziende}, {"norme.json", norme}, {"luoghi.json", luoghi}, {"tratti.json", tratti},
        {"regolamenti.json", regolamenti}, {"festivita.json", festivita}, {"calendari.json", calendari}, {"scuole.json", scuole},
        {"committenti.json", committenti}, {"contratti.json", contratti}, {"gruppi_servizi.json", gruppi_servizi},
        {"servizi.json", servizi}, {"corse.json", corse}, {"mezzi.json", mezzi}, {"rimesse.json", rimesse},
        {"tempi_sosta.json", tempi_sosta}, {"persone.json", persone}, {"assenze.json", assenze}, {"fermi.json", fermi},
        {"turni.json", turni}, {"rotazioni.json", rotazioni}, {"servizi_fissi.json", servizi_fissi},
        {"assegnazioni.json", assegnazioni}, {"blocchi.json", blocchi}, {"profili_elenchi.json", profili_elenchi},
        {"elenco_utenti.json", elenco_utenti}, {"profili_schede.json", profili_schede}, {"schede_servizi.json", schede_servizi},
        {"stradari.json", stradari}, {"giri.json", giri}, {"schede_ditta.json", schede_ditta}, {"linee.json", linee}, {"preavvisi.json", preavvisi},
        {"profili_schede_persona.json", profili_schede_persona}, {"schede_persona.json", schede_persona}};
    for (const auto& [nome, f] : conversioni)
        if (file == nome) return f(d, pk);
    throw std::logic_error("file del formato senza conversione: " + file);
}

// Indici generali di un file letto, ricavati con lo schema e non file per file: codici degli elementi degli elenchi
// principali, e titolare degli elementi che appartengono a un altro (vedi Lettura).
void indicizza(const std::string& file, const std::string& schema, int versione, const JsonDati& d, Lettura& out) {
    for (const auto& [chiave, valore] : d.items()) {
        if (!valore.is_array()) continue;
        const std::string elenco = "/" + escape(chiave);
        const auto livelli = SchemiDati::incorporati().livelli(schema, versione, elenco + "/0");
        const JsonDati* titolare = livelli.size() == 3 ? livelli[2].titolare : nullptr;
        const std::string campo = titolare ? titolare->at("campo").get<std::string>() : std::string();
        auto& codici = out.codici[{file, chiave}];
        for (std::size_t i = 0; i < valore.size(); ++i) {
            const JsonDati& e = valore[i];
            if (!e.is_object()) continue;
            const auto c = e.find("codice");
            if (c != e.end() && c->is_string()) codici.emplace(c->get<std::string>(), i);
            const auto t = titolare ? e.find(campo) : e.end();
            if (t != e.end() && t->is_string()) out.titolari[file][indice(elenco, i)] = t->get<std::string>();
        }
    }
}

// Conta i valori di un documento (gia' conforme allo schema) secondo la loro classe: la marcatura piu' vicina, come nel
// filtro delle uscite. Un valore e' un testo, un numero o un vero/falso; gli oggetti e gli elenchi si attraversano.
void conta_classi(const JsonDati& radice, const JsonDati& valore, const JsonDati& nodo, Classe classe, Lettura::ValoriRiservati& out,
                  int profondita = 0) {
    if (profondita > 64) return;   // lo schema dei file e' molto meno profondo
    const JsonDati& definizione = nodo.is_object() && nodo.contains("$ref") ? SchemiDati::risolvi(radice, nodo) : nodo;
    for (const JsonDati* n : {&definizione, &nodo})
        if (n->is_object() && n->contains("x-kzero-classe")) {
            const std::string c = n->at("x-kzero-classe").get<std::string>();
            classe = c == "personale" ? Classe::Personale : c == "particolare" ? Classe::Particolare : Classe::Comune;
        }
    if (valore.is_object()) {
        const auto props = definizione.find("properties");
        for (const auto& [k, v] : valore.items()) {
            const bool previsto = props != definizione.end() && props->contains(k);
            conta_classi(radice, v, previsto ? props->at(k) : JsonDati::object(), classe, out, profondita + 1);
        }
        return;
    }
    if (valore.is_array()) {
        const auto items = definizione.find("items");
        for (const auto& v : valore)
            conta_classi(radice, v, items != definizione.end() && items->is_object() ? *items : JsonDati::object(), classe, out,
                         profondita + 1);
        return;
    }
    if (classe == Classe::Personale) ++out.personali;
    if (classe == Classe::Particolare) ++out.particolari;
}

Problem problema(Check c, const std::string& file, std::string puntatore, std::vector<Param> param = {}, int variante = 0) {
    return Problem{c, variante, Source{file, std::move(puntatore), 0, 0}, std::move(param)};
}

}  // namespace

void leggi_file(const std::string& file, const std::string& testo, Lettura& out, const ValoriCassaforte* cassaforte) {
    const FileDati* trovato = file_dati_per_nome(file);
    if (!trovato) throw std::logic_error("file che non fa parte del formato: " + file);
    const FileDati& f = *trovato;
    out.presenti.insert(f.file);
    if (const auto codifica = codifica_sbagliata(testo)) {
        Problem p = codifica->utf16 ? problema(Check::NotUtf8, f.file, "", {}, 1)
                                    : problema(Check::NotUtf8, f.file, "",
                                               {number_param("riga", codifica->riga), number_param("colonna", codifica->colonna)}, 0);
        p.where.line = codifica->riga;
        p.where.column = codifica->colonna;
        out.problemi.push_back(p);
        return;
    }
    // Un byte zero non puo' stare in un file JSON (nemmeno dentro un testo), e la libreria JSON lo prende per la fine del
    // file: un file valido seguito da zeri e da altro testo verrebbe letto a meta' (K-009, file rovinati o preparati).
    if (const std::size_t zero = testo.find('\0'); zero != std::string::npos) {
        const auto [riga, colonna] = riga_e_colonna(testo, zero);
        Problem p = problema(Check::InvalidJson, f.file, "", {number_param("riga", riga), number_param("colonna", colonna)}, 1);
        p.where.line = riga;
        p.where.column = colonna;
        out.problemi.push_back(p);
        return;
    }
    Analisi a = analizza(testo);
    if (!a.documento) {
        Problem p = problema(Check::InvalidJson, f.file, "", {number_param("riga", a.riga), number_param("colonna", a.colonna)},
                             a.numero_enorme ? 2 : 0);
        p.where.line = a.riga;
        p.where.column = a.colonna;
        out.problemi.push_back(p);
        return;
    }
    if (!a.chiavi_ripetute.empty()) {
        for (const std::string& p : a.chiavi_ripetute) out.problemi.push_back(problema(Check::DuplicateKey, f.file, p));
        return;
    }
    JsonDati d = std::move(*a.documento);
    if (!d.is_object() || !d.contains("schema") || !d.at("schema").is_string()) {
        out.problemi.push_back(problema(Check::WrongSchema, f.file, d.is_object() ? "/schema" : "",
                                        {text_param("atteso", f.schema)}, 0));
        return;
    }
    if (d.at("schema").get<std::string>() != f.schema) {
        out.problemi.push_back(problema(Check::WrongSchema, f.file, "/schema",
                                        {text_param("trovato", d.at("schema").get<std::string>()), text_param("atteso", f.schema)}, 1));
        return;
    }
    std::string supportate;
    for (int v : f.versioni) supportate += (supportate.empty() ? "" : ", ") + std::to_string(v);
    const auto versione = d.find("schema_versione");
    if (versione == d.end() || !versione->is_number_integer()) {
        out.problemi.push_back(problema(Check::UnsupportedVersion, f.file, versione == d.end() ? "" : "/schema_versione",
                                        {text_param("supportate", supportate)}, 1));
        return;
    }
    const long long v = versione->get<long long>();
    if (std::find(f.versioni.begin(), f.versioni.end(), v) == f.versioni.end()) {
        out.problemi.push_back(problema(Check::UnsupportedVersion, f.file, "/schema_versione",
                                        {number_param("versione", v), text_param("supportate", supportate)}, 0));
        return;
    }
    // Cassaforte (K-010): i valori in chiaro si contano prima dell'unione; poi i valori della cassaforte si mettono ognuno
    // nel suo elemento, per codice (classi.hpp). Un valore che non trova il suo posto ferma il file.
    const bool con_cassaforte = out.cassaforte_dichiarata && f.file != "pacchetto.json";
    if (con_cassaforte) {
        const ValoriPerClasse chiari = conta_valori(d, f.schema, static_cast<int>(v));
        out.in_chiaro.personali += chiari.personali;
        out.in_chiaro.particolari += chiari.particolari;
        if (cassaforte) {
            std::vector<const Voce*> voci;
            for (const Voce* x : cassaforte->voci)
                if (x->file == f.file) voci.push_back(x);
            if (!voci.empty() && !unisci(f.file, d, voci, out.problemi)) return;
        }
    }
    std::vector<ErroreSchema> errori = valida(d, f.schema, static_cast<int>(v));
    if (con_cassaforte && !(out.leggibili.personali && out.leggibili.particolari)) {
        // Per chi non puo' leggere una classe, i campi obbligatori di quella classe valgono come presenti ma non leggibili.
        // Un dato personale puo' stare tra i legati (luoghi sensibili), che si decifrano solo con tutti e due i permessi: senza
        // tutti e due non si sa quale manca davvero.
        errori.erase(std::remove_if(errori.begin(), errori.end(),
                                    [&](const ErroreSchema& e) {
                                        if (e.campo_mancante.empty()) return false;
                                        const Classe c = SchemiDati::incorporati().classe(
                                            f.schema, static_cast<int>(v), e.puntatore + "/" + escape(e.campo_mancante));
                                        return (c == Classe::Personale && !(out.leggibili.personali && out.leggibili.particolari)) ||
                                               (c == Classe::Particolare && !out.leggibili.particolari);
                                    }),
                     errori.end());
    }
    if (!errori.empty()) {
        for (const ErroreSchema& e : errori) {
            // Il valore sbagliato di un campo personale o particolare segue le classi dei dati.
            Param dettaglio = text_param("dettaglio", e.messaggio);
            const Classe classe = SchemiDati::incorporati().classe(f.schema, static_cast<int>(v), e.puntatore);
            if (classe != Classe::Comune) {
                dettaglio.sensitivity = classe == Classe::Personale ? Param::Sensitivity::Personal : Param::Sensitivity::Particular;
                dettaglio.hidden = e.messaggio_senza_valore;
            }
            // K-014: un campo obbligatorio particolare che manca rivela un dato particolare (variante 1): puo' essere obbligatorio
            // solo per alcuni valori di un altro dato particolare (es. la descrizione del tipo per un servizio "altro", che dice il
            // tipo di servizio). Come per un valore sbagliato, conta la classe del campo, ricavata dallo schema.
            const bool particolare_mancante =
                !e.campo_mancante.empty() && SchemiDati::incorporati().classe(f.schema, static_cast<int>(v),
                                                                              e.puntatore + "/" + escape(e.campo_mancante)) ==
                                                 Classe::Particolare;
            out.problemi.push_back(problema(Check::SchemaViolation, f.file, e.puntatore, {dettaglio}, particolare_mancante ? 1 : 0));
        }
        return;
    }
    converti(f.file, d, out.pacchetto);
    // K-037: il motivo dei visti sull'ora (particolare) manca anche a chi non puo' leggerlo: solo chi puo' leggerlo sa se manca davvero
    // (K-CTR-214 variante 17).
    if (f.file == "schede_persona.json" && !out.leggibili.particolari)
        for (kzero::PersonCard& k : out.pacchetto.person_cards)
            for (kzero::PersonTimeSeen& s : k.times_seen) s.reason_known = false;
    indicizza(f.file, f.schema, static_cast<int>(v), d, out);
    const JsonDati& schema = *SchemiDati::incorporati().schema(f.schema, static_cast<int>(v));
    Lettura::ValoriRiservati valori;
    conta_classi(schema, d, schema, Classe::Comune, valori);
    if (valori.personali + valori.particolari > 0) out.riservati[f.file] = valori;
    out.versioni[f.file] = static_cast<int>(v);
    out.documenti[f.file] = std::move(d);
}

Lettura leggi_pacchetto(const Sorgente& sorgente, const ValoriCassaforte* cassaforte) {
    Lettura out;
    std::set<std::string>& presenti = out.presenti;
    std::set<std::string> cartelle;   // cartelle con il nome di un file del formato
    for (const auto& v : sorgente.voci()) {
        if (file_dati_per_nome(v.nome)) {
            presenti.insert(v.nome);
            if (v.cartella) {
                // Un errore proprio: il file c'e' (non mancano i suoi elementi), ma non si puo' leggere. Cosi' i
                // controlli sul contenuto non partono e non si hanno errori a catena sui codici mancanti.
                cartelle.insert(v.nome);
                out.problemi.push_back(problema(Check::DirectoryInsteadOfFile, v.nome, "", {text_param("file", v.nome)}));
            }
            continue;
        }
        // La cassaforte e il suo registro (K-010) li legge chi apre la cassaforte, non questo lettore.
        if (v.nome == cassaforte::kFile && !v.cartella) {
            out.cassaforte_presente = true;
            continue;
        }
        if (v.nome == registro::kFile && !v.cartella) continue;
        out.problemi.push_back(problema(Check::UnknownFile, v.nome, "", {text_param("file", v.nome)}, v.cartella ? 1 : 0));
    }
    if (!presenti.count("pacchetto.json")) out.problemi.push_back(problema(Check::MissingManifest, "pacchetto.json", ""));

    const ValoriCassaforte* usabili = nullptr;   // i valori della cassaforte, se sono di questa chiusura
    for (const FileDati& f : file_dati()) {
        if (presenti.count(f.file) && !cartelle.count(f.file)) {
            FileLetto letto = sorgente.leggi(f.file, kMassimoByteFile);
            switch (letto.esito) {
                case FileLetto::Esito::Letto: leggi_file(f.file, letto.testo, out, usabili); break;
                case FileLetto::Esito::TroppoGrande:
                    out.problemi.push_back(
                        problema(Check::FileTooBig, f.file, "", {number_param("massimo", static_cast<long long>(kMassimoMBFile))}));
                    break;
                case FileLetto::Esito::Illeggibile: out.problemi.push_back(problema(Check::UnreadableFile, f.file, "")); break;
                case FileLetto::Esito::CollegamentoRotto:
                    out.problemi.push_back(problema(Check::UnreadableFile, f.file, "", {}, 1));
                    break;
                case FileLetto::Esito::NonNormale: out.problemi.push_back(problema(Check::NotRegularFile, f.file, "")); break;
                case FileLetto::Esito::FuoriCartella: out.problemi.push_back(problema(Check::LinkOutsideFolder, f.file, "")); break;
            }
        }
        if (f.file != "pacchetto.json") continue;
        // Dopo il manifesto si sa se il pacchetto ha una cassaforte (versione 2): da qui in poi si legge di conseguenza.
        if (!out.usato("pacchetto.json")) continue;
        const kzero::Manifest& m = out.pacchetto.manifest;
        out.cassaforte_dichiarata = !m.vault_id.empty();
        if (!out.cassaforte_dichiarata) {
            if (out.cassaforte_presente)
                out.problemi.push_back(problema(Check::VaultUndeclared, "pacchetto.json",
                                                out.versioni.at("pacchetto.json") >= 2 ? "/cassaforte" : ""));
            continue;
        }
        out.leggibili = Visibilita{false, false};
        out.pacchetto.personal_known = false;
        if (!out.cassaforte_presente) {
            out.problemi.push_back(problema(Check::VaultMissing, "pacchetto.json", "/cassaforte"));
            continue;
        }
        if (!cassaforte) continue;
        if (cassaforte->id != m.vault_id) throw std::logic_error("lettura: valori di un'altra cassaforte");
        if (static_cast<long long>(cassaforte->generazione) != m.vault_generation) {
            out.problemi.push_back(problema(Check::VaultGenerationMismatch, "pacchetto.json", "/cassaforte/generazione",
                                            {number_param("manifesto", m.vault_generation),
                                             number_param("cassaforte", static_cast<long long>(cassaforte->generazione))}));
            continue;
        }
        usabili = cassaforte;
        out.leggibili = cassaforte->leggibili;
        out.pacchetto.personal_known = out.leggibili.personali;
    }

    // Valori della cassaforte per file che non ci sono o che non sono stati letti: senza il loro elemento (uno per file e
    // classe, non uno per valore).
    if (usabili) {
        std::set<std::pair<std::string, int>> senza_file;
        for (const Voce* x : usabili->voci)
            if (!presenti.count(x->file) || cartelle.count(x->file)) senza_file.insert({x->file, x->classe == Classe::Particolare ? 1 : 0});
        for (const auto& [file, classe] : senza_file)
            out.problemi.push_back(problema(Check::VaultValueOrphan, file, "",
                                            {text_param("file", file), text_param("elemento", "il file " + file + ", che manca")}, classe));
    }
    // Dati personali o particolari in chiaro: nei file normali accanto alla cassaforte, o in un pacchetto senza cassaforte
    // che non dice di avere dati inventati.
    if (out.usato("pacchetto.json")) {
        const kzero::Manifest& m = out.pacchetto.manifest;
        Lettura::ValoriRiservati chiari = out.in_chiaro;
        if (!out.cassaforte_dichiarata) {
            chiari = {};
            for (const auto& [file, x] : out.riservati) {
                chiari.personali += x.personali;
                chiari.particolari += x.particolari;
            }
        }
        if (chiari.personali + chiari.particolari > 0 && (out.cassaforte_dichiarata || !m.invented))
            out.problemi.push_back(problema(Check::ClearPersonalData, "", "",
                                            {number_param("personali", static_cast<long long>(chiari.personali)),
                                             number_param("particolari", static_cast<long long>(chiari.particolari))},
                                            out.cassaforte_dichiarata ? 1 : 0));
    }
    return out;
}

std::optional<ManifestoLetto> leggi_manifesto(const Sorgente& sorgente) {
    const FileLetto letto = sorgente.leggi("pacchetto.json", kMassimoByteFile);
    if (letto.esito != FileLetto::Esito::Letto) return std::nullopt;
    Lettura l;
    leggi_file("pacchetto.json", letto.testo, l);
    if (!l.usato("pacchetto.json")) return std::nullopt;
    const kzero::Manifest& m = l.pacchetto.manifest;
    ManifestoLetto out;
    out.codice = m.code;
    out.versione = l.versioni.at("pacchetto.json");
    out.cassaforte = !m.vault_id.empty();
    out.id = m.vault_id;
    out.generazione = static_cast<std::uint32_t>(m.vault_generation);
    out.dati_inventati = m.invented;
    out.documento = l.documenti.at("pacchetto.json");
    return out;
}

}  // namespace kzero::api
