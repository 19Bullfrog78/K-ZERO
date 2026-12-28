#pragma once
// K-Zero - strumenti delle prove (K-046): un pacchetto in memoria chiuso in una cartella di lavoro, e i comandi del programma lanciati su di lui dalla
// loro tabella (password, valori dell'ingresso, cassaforte e registro degli accessi veri; Argon2id leggero e ora fissa). Dati inventati.
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "cassaforte_prove.hpp"
#include "errori.hpp"
#include "lettore.hpp"

namespace kzero::prove {

namespace fs = std::filesystem;
using kzero::api::JsonDati;
using kzero::api::PacchettoInMemoria;
using kzero::api::Risultato;
using Righe = std::vector<std::string>;

inline const std::string kPw = "cavallo pesca lampione verde";

struct Prova {
    CartellaDiLavoro lavoro;
    AmbienteDiProva amb;
    std::string valori;
    std::size_t letti = 0;
    fs::path base;

    explicit Prova(const PacchettoInMemoria& m) : base(lavoro / "base") {
        fs::create_directories(lavoro / "chiaro");
        for (const auto& [f, t] : m.file) std::ofstream(lavoro / "chiaro" / f, std::ios::binary) << t;
        const_cast<kzero::api::accesso::Ambiente&>(amb.ambiente()).valori = [this]() -> int {
            return letti < valori.size() ? static_cast<unsigned char>(valori[letti++]) : -1;
        };
        lancia({"chiudi", (lavoro / "chiaro").string(), "--scrivi", base.string(), "--utente", "A", "--conservazione", "2099-12-31"});
    }
    Risultato lancia(const Righe& a, const Righe& righe = {}, const Righe& password = {kPw}) {
        amb.password = password;
        valori.clear();
        for (const std::string& r : righe) valori += r + "\n";
        letti = 0;
        return comando(a);
    }
    fs::path copia(const std::string& nome) {
        const fs::path p = lavoro / nome;
        fs::remove_all(p);
        fs::copy(base, p, fs::copy_options::recursive);
        return p;
    }
    // L'ultima voce del registro prima di quella che scrive kzero registro: il comando e le classi mostrate.
    JsonDati voce(const fs::path& p) {
        const JsonDati j = JsonDati::parse(lancia({"registro", p.string(), "--utente", "A", "--formato", "json"}).uscita);
        return j.at("voci").at(j.at("voci").size() - 2);
    }
};
// I file della cartella, con il loro contenuto.
inline std::map<std::string, std::string> contenuto(const fs::path& p) {
    std::map<std::string, std::string> m;
    for (const auto& f : fs::directory_iterator(p)) {
        std::ifstream in(f.path(), std::ios::binary);
        m[f.path().filename().string()] = std::string(std::istreambuf_iterator<char>(in), {});
    }
    return m;
}
inline std::string codice_dell_errore(const std::function<void()>& f) {
    try {
        f();
    } catch (const kzero::api::ErroreKZero& e) {
        return e.definizione().codice;
    }
    return "nessun errore";
}

// "K-ERR-069: ..." (vuoto se nessun errore).
inline std::string messaggio_dell_errore(const std::function<void()>& f) {
    try {
        f();
    } catch (const kzero::api::ErroreKZero& e) {
        return e.definizione().codice + ": " + e.messaggio();
    }
    return std::string();
}

}  // namespace kzero::prove
