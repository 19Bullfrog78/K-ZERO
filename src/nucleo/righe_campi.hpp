#pragma once
// K-Zero - i pezzi delle righe "campo: valore" che i comandi a mano leggono dall'ingresso standard: spazi, separatori, codici, numeri, km, giorni.
// In comune tra le schede della ditta (K-029) e le linee (K-045); l'orario anche con le schede persona (K-046). Le righe arrivano gia' pulite e
// nei limiti (l'API, campi_ingresso.hpp).

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "tempo.hpp"

namespace kzero::righe {

inline double tre_decimali(double v) { return std::round(v * 1000.0) / 1000.0; }

inline std::string pulito(std::string t) {
    std::size_t a = 0, b = t.size();
    while (a < b && (t[a] == ' ' || t[a] == '\t')) ++a;
    while (b > a && (t[b - 1] == ' ' || t[b - 1] == '\t')) --b;
    return t.substr(a, b - a);
}
inline std::string minuscolo(std::string t) {
    for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return t;
}
inline std::vector<std::string> dividi(const std::string& t, char sep) {
    std::vector<std::string> out;
    std::string x;
    for (char c : t) {
        if (c == sep) {
            out.push_back(pulito(x));
            x.clear();
        } else {
            x += c;
        }
    }
    out.push_back(pulito(x));
    return out;
}
// Le parole separate da spazi.
inline std::vector<std::string> parole(const std::string& t) {
    std::vector<std::string> out;
    std::istringstream in(t);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}
inline bool codice_ok(const std::string& c) {
    if (c.empty() || c.size() > 64) return false;
    return std::all_of(c.begin(), c.end(), [](char x) {
        return std::isalnum(static_cast<unsigned char>(x)) || x == '-' || x == '_' || x == '.';
    });
}
inline std::optional<int> intero(const std::string& t, int massimo) {
    if (t.empty() || t.size() > 6 || !std::all_of(t.begin(), t.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
        return std::nullopt;
    const int n = std::stoi(t);
    if (n > massimo) return std::nullopt;
    return n;
}
// Un numero di km: cifre con la virgola o il punto (al massimo tre decimali), da 0 a 9999.
inline std::optional<double> km_di(std::string t) {
    std::replace(t.begin(), t.end(), ',', '.');
    if (t.empty() || t.size() > 9) return std::nullopt;
    int punti = 0, decimali = 0;
    for (char c : t) {
        if (c == '.') {
            if (++punti > 1) return std::nullopt;
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        if (punti) ++decimali;
    }
    if (t.front() == '.' || t.back() == '.' || decimali > 3) return std::nullopt;
    const double v = std::stod(t);
    if (v > 9999) return std::nullopt;
    return tre_decimali(v);
}
// Un orario HH:MM del formato: al massimo 47:59, come la definizione "orario" degli schemi (K-046: una funzione sola per tutte le righe).
inline std::optional<Minutes> ora_di(const std::string& t) {
    const auto m = minutes_from_text(t);
    return m && *m < 48 * 60 ? m : std::nullopt;
}
inline std::optional<Weekday> giorno_di(const std::string& t) {
    static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
    const std::string m = minuscolo(t);
    for (int i = 0; i < 7; ++i)
        if (m == nomi[i]) return static_cast<Weekday>(i);
    return std::nullopt;
}

}  // namespace kzero::righe
