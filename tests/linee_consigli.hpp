#pragma once
// K-Zero - strumenti delle prove dei cambi temporanei delle linee e di quello che e' scritto a mano nei loro calendari (K-046, K-047): i parametri dei comandi,
// il pacchetto con una deviazione, e i consigli dei messaggi letti ed eseguiti uno per uno. Dati inventati.
#include <gtest/gtest.h>

#include <regex>

#include "linee_prove.hpp"

namespace kzero::prove::linee {


#define C_E(testo, x) EXPECT_TRUE(contiene(testo, x)) << "manca \"" << (x) << "\" in:\n" << (testo)
#define NON_C_E(testo, x) EXPECT_FALSE(contiene(testo, x)) << "c'e' \"" << (x) << "\" in:\n" << (testo)

using Righe = std::vector<std::string>;
inline const PacchettoInMemoria& due() {
    static const PacchettoInMemoria m = con_due_linee(pacchetto_demo());
    return m;
}
inline Cambia dev(const char* dal, const char* al = "", const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
    };
}
inline Cambia quale(int n, const char* al = "", bool riapri = false, const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.deviazione = n;
        if (*al) p.al = giorno(al);
        p.riapri = riapri;
    };
}
inline Cambia ferma(const char* corse, const char* dal, const char* al = "", const char* chi = "causa_esterna") {
    return [=](auto& p) {
        p.corse = corse;
        p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
        p.decisa_da = chi;
    };
}
inline Cambia date(const char* quali, const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.date = quali;
    };
}
inline const Righe kSalta = {"motivo: Lavori a Castelrovo", "togli fermata: F-CASTELROVO-ALTO", "km: F-PRADELLO pieni 12,0"};
inline std::string gira(const PacchettoInMemoria& m, const char* d, const char* corsa = "CL-000001") { return linee::gira(lettura(m), corsa, giorno(d)); }
inline JsonDati corsa_json(const PacchettoInMemoria& m, const char* corsa = "CL-000001") {
    JsonDati d = documento(m, "linee.json");
    return per_codice_json(d["corse"], corsa);
}
inline Cambia json(const Cambia& f) {
    return [f](auto& p) {
        f(p);
        p.formato = kzero::api::Formato::Json;
    };
}
// Dopo ogni comando riuscito: nessun errore nuovo nei dati, e mai due corse lo stesso giorno (gira lancia).
inline void a_posto(const PacchettoInMemoria& m, const std::string& quale) {
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << quale << "\n" << c.testo();
    for (const char* x : {"K-CTR-013", "K-CTR-014", "K-CTR-251", "K-CTR-254"}) EXPECT_EQ(c.quanti(x), 0) << quale << "\n" << c.testo();
    const Lettura l = lettura(m);
    for (const LineTrip& t : l.pacchetto.line_register.trips) giorni_della_corsa(l, t.code);
}

// Correzioni del K-046, M2: nel file, in un giorno, la corsa fa un altro percorso (la versione al posto della deviazione, o al contrario). Il comando che lo
// perderebbe si ferma, e il messaggio dice i comandi con le date. La prova li legge dal messaggio e li esegue: chi li segue arriva fino in fondo.
inline const Righe kPiuPresto = {"motivo: Lavori sulla strada", "orario: F-STAZIONE 05:55"}, kAncoraPrima = {"motivo: Mercato", "orario: F-STAZIONE 05:50"};
// Quello che fa la corsa ogni giorno (niente: ""), detto con il contenuto: una deviazione divisa in due ha due codici ma lo stesso contenuto.
inline std::map<Day, std::string> percorsi(const PacchettoInMemoria& m, const char* corsa = "CL-000001") {
    const Lettura l = lettura(m);
    const LineTrip& t = *l.pacchetto.line_register.trip(corsa);
    std::map<Code, std::string> contenuto;
    for (const LineTripVersion& v : t.versions) contenuto[v.trip] = scrittura::contenuto(v).dump();
    for (const LineDeviation& d : t.deviations) contenuto[d.trip] = scrittura::contenuto(d).dump();
    std::map<Day, std::string> out;
    for (const auto& [d, c] : giorni_della_corsa(l, corsa)) out[d] = contenuto.at(c);
    return out;
}
struct Consiglio {
    std::vector<std::string> comandi;
    bool ripetere = true;
};
inline Consiglio consiglio(const std::string& e) {
    Consiglio c;
    c.ripetere = contiene(e, ". Poi ripetere il comando. Niente e' cambiato.");
    EXPECT_NE(c.ripetere, contiene(e, ". Non serve ripetere questo comando: e' gia' nei passi. Niente e' cambiato.")) << e;
    std::smatch x;
    if (!std::regex_search(e, x, std::regex("Per scrivere quei giorni nel registro: (.*?)\\. (Poi ripetere|Non serve)"))) {
        ADD_FAILURE() << "nessun consiglio in:\n" << e;
        return c;
    }
    std::string passi = x[1];
    for (std::size_t i; (i = passi.find("; poi ")) != std::string::npos; passi = passi.substr(i + 6)) c.comandi.push_back(passi.substr(0, i));
    c.comandi.push_back(passi);
    return c;
}
// Esegue un comando del consiglio. stesse: il motivo e le modifiche della deviazione 1, da riscrivere in quella nuova (la 2 e' sempre kAncoraPrima); altri: "gli
// altri valori di questo comando".
inline PacchettoInMemoria esegui(const PacchettoInMemoria& m, const std::string& comando, const Righe& stesse, const Righe& altri = {}) {
    std::smatch x;
    if (std::regex_match(comando, x, std::regex("kzero togli-deviazione --corsa (\\S+) --deviazione (\\d+) \\(non le resta nessun giorno\\)")))
        return passo(m, "togli-deviazione", quale(std::stoi(x[2]), "", false, x.str(1).c_str())).m;
    if (std::regex_match(comando, x, std::regex("kzero correggi-deviazione --corsa (\\S+) --deviazione (\\d+) con (.*)"))) {
        Righe righe;
        const std::string valori = x[3];
        const std::regex riga("\"([^\"]*)\"");
        for (std::sregex_iterator i(valori.begin(), valori.end(), riga), fine; i != fine; ++i) righe.push_back((*i)[1]);
        if (contiene(valori, "gli altri valori di questo comando")) righe.insert(righe.end(), altri.begin(), altri.end());
        return passo(m, "correggi-deviazione", quale(std::stoi(x[2]), "", false, x.str(1).c_str()), righe).m;
    }
    if (std::regex_match(comando, x, std::regex("kzero nuova-deviazione --corsa (\\S+) --dal (\\S+?)(?: --al (\\S+)|, senza --al,) con (?:\"(giorni: [^\"]*)\" e )?lo stesso motivo e le stesse "
                                                "modifiche della deviazione (\\d+)(?: \\(intanto in quei giorni la corsa risulta due volte: alla fine una sola\\))?"))) {
        Righe righe = x[5] == "2" ? kAncoraPrima : stesse;
        if (x[4].matched) righe.push_back(x[4]);
        return passo(m, "nuova-deviazione", dev(x.str(2).c_str(), x.str(3).c_str(), x.str(1).c_str()), righe).m;
    }
    if (std::regex_match(comando, x, std::regex("kzero interrompi-corse --corse (\\S+) --dal (\\S+) --al (\\S+)")))
        return passo(m, "interrompi-corse", ferma(x.str(1).c_str(), x.str(2).c_str(), x.str(3).c_str()), con_conferma("Neve")).m;
    if (std::regex_match(comando, x, std::regex("kzero aggiungi-date-corsa --corsa (\\S+) --date \"([^\"]+)\"")))
        return passo(m, "aggiungi-date-corsa", date(x.str(2).c_str(), x.str(1).c_str()), {"motivo: Fiera"}).m;
    ADD_FAILURE() << "comando non riconosciuto: " << comando;
    return m;
}
inline PacchettoInMemoria a_mano(const PacchettoInMemoria& m, const char* calendario, const std::function<void(JsonDati&)>& f) {
    PacchettoInMemoria x = m;
    cambia(x, "calendari.json", [&](JsonDati& d) { f(per_codice_json(d["calendari"], calendario)); });
    return x;
}
inline std::function<void(JsonDati&)> campo(const char* nome, const JsonDati& valore) {
    return [=](JsonDati& c) { c[nome] = valore; };
}
// Il comando che fa scattare il rifiuto riscrive i calendari della corsa senza cambiare nessun giorno: il calendario di base diventa il suo gemello. Dal K-047
// interrompi-corse e aggiungi-date-corsa non si fermano piu' per i giorni che non li riguardano (test_linee_a_mano.cpp): prima delle correzioni del K-047 era
// un'interruzione in un giorno che non c'entrava.
inline const Righe kGemello = {"calendario: CAL-GEMELLO"};
inline Cambia versione_uno(const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.versione = 1;
    };
}
inline PacchettoInMemoria con_gemello(PacchettoInMemoria m) {
    cambia(m, "calendari.json", [](JsonDati& d) {
        JsonDati x = per_codice_json(d["calendari"], "CAL-FERIALI");
        x["codice"] = "CAL-GEMELLO";
        x["nome"] = "Un altro calendario con gli stessi giorni";
        x.erase("codici_esterni");
        d["calendari"].push_back(x);
    });
    return m;
}
// Il rifiuto, i comandi attesi nel messaggio, il comando ripetuto: tutto riesce, e ogni giorno la corsa fa quello che diceva il file.
inline void segui_il_consiglio(const PacchettoInMemoria& com_e, const std::vector<std::string>& attesi, const std::string& quale) {
    SCOPED_TRACE(quale);
    const PacchettoInMemoria m = con_gemello(com_e);
    const std::map<Day, std::string> nel_file = percorsi(m);
    const std::string e = errore(m, "correggi-corsa-linea", versione_uno(), kGemello);
    C_E(e, "K-ERR-076");
    const Consiglio c = consiglio(e);
    EXPECT_EQ(c.comandi, attesi) << e;
    EXPECT_TRUE(c.ripetere);
    PacchettoInMemoria x = m;
    for (const std::string& comando : c.comandi) x = esegui(x, comando, kPiuPresto);
    const Passo p = passo(x, "correggi-corsa-linea", versione_uno(), kGemello);
    EXPECT_EQ(percorsi(p.m), nel_file);
    a_posto(p.m, quale);
}
inline const std::string kCorreggi1 = "kzero correggi-deviazione --corsa CL-000001 --deviazione 1 con ", kNuova = "kzero nuova-deviazione --corsa CL-000001 --dal ",
                  kStesse = " con lo stesso motivo e le stesse modifiche della deviazione 1", kPresi = kStesse + " (intanto in quei giorni la corsa risulta due volte: alla fine una sola)";
inline PacchettoInMemoria con_deviazione(const char* dal, const char* al, const Righe& altre = {}) {
    Righe r = kPiuPresto;
    r.insert(r.end(), altre.begin(), altre.end());
    return passo(due(), "nuova-deviazione", dev(dal, al), r).m;
}
inline const PacchettoInMemoria& marzo() {
    static const PacchettoInMemoria m = con_deviazione("2027-03-01", "2027-03-19");
    return m;
}

}  // namespace kzero::prove::linee
