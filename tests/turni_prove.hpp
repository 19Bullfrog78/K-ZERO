#pragma once
// K-Zero - strumenti delle prove dei turni con la loro storia (K-047): il demo alla versione 2, una versione aggiunta a mano nel file, le uscite che leggono i turni.
// Dati inventati.
#include <gtest/gtest.h>

#include "esecutori.hpp"
#include "linee_prove.hpp"
#include "turni.hpp"
#include "turni_scrittura.hpp"

namespace kzero::prove::turni {

using namespace kzero::prove::linee;

#ifndef C_E
#define C_E(testo, x) EXPECT_TRUE(contiene(testo, x)) << "manca \"" << (x) << "\" in:\n" << (testo)
#define NON_C_E(testo, x) EXPECT_FALSE(contiene(testo, x)) << "c'e' \"" << (x) << "\" in:\n" << (testo)
#endif

// turni.json come lo scrive un comando: la versione 2.
inline PacchettoInMemoria alla_2(PacchettoInMemoria m) {
    m.file["turni.json"] = kzero::api::turni::documento(lettura(m).pacchetto).dump(2);
    return m;
}
inline JsonDati turno_json(const PacchettoInMemoria& m, const std::string& turno) {
    JsonDati d = documento(m, "turni.json");
    return per_codice_json(d["turni"], turno);
}
// Cambia un turno nel file, alla versione 2.
inline PacchettoInMemoria nel_turno(const PacchettoInMemoria& m, const std::string& turno, const std::function<void(JsonDati&)>& f) {
    PacchettoInMemoria x = alla_2(m);
    cambia(x, "turni.json", [&](JsonDati& d) { f(per_codice_json(d["turni"], turno)); });
    return x;
}
inline JsonDati& versione(JsonDati& turno, int numero) {
    for (JsonDati& v : turno["versioni"])
        if (v.at("numero") == numero) return v;
    throw std::logic_error("versione non trovata");
}
// Una versione nuova scritta a mano nel file: copia della 1, con i suoi periodi e una modifica; alla 1 restano i periodi dati.
inline PacchettoInMemoria due_versioni(const PacchettoInMemoria& m, const std::string& turno, const JsonDati& quando_1, const JsonDati& quando_2, const std::function<void(JsonDati&)>& f) {
    return nel_turno(m, turno, [&](JsonDati& t) {
        JsonDati v = versione(t, 1);
        v["numero"] = 2;
        v["nata_da"] = 1;
        v["quando"] = quando_2;
        f(v);
        versione(t, 1)["quando"] = quando_1;
        t["versioni"].push_back(v);
    });
}
inline kzero::api::Risultato leggi(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, bool json = false, kzero::api::Visibilita mostra = {true, true}) {
    kzero::api::Parametri p;
    p.argomenti = {"prova"};
    if (f) f(p);
    p.formato = json ? kzero::api::Formato::Json : kzero::api::Formato::Testo;
    p.includi_dati_personali = mostra.personali;
    p.includi_dati_particolari = mostra.particolari;
    kzero::api::accesso::LetturaPerComando lc;
    lc.lettura = lettura(m);
    lc.visibilita = mostra;
    const kzero::api::DefinizioneComando& c = *kzero::api::trova_comando(comando);
    if (comando == "giornata") return kzero::api::giornata_su(c, p, std::move(lc));
    if (comando == "ore") return kzero::api::ore_su(c, p, std::move(lc));
    if (comando == "controlla") return kzero::api::controlla_su(c, p, std::move(lc));
    throw std::logic_error("comando non previsto: " + comando);
}
inline kzero::api::Risultato giornata(const PacchettoInMemoria& m, const char* data, bool json = false, kzero::api::Visibilita mostra = {true, true}) {
    return leggi(m, "giornata", [&](auto& p) { p.data = giorno(data); }, json, mostra);
}
// Il turno in quel giorno, dall'uscita JSON della giornata (nullo: non c'e').
inline JsonDati nella_giornata(const PacchettoInMemoria& m, const char* data, const std::string& turno) {
    const JsonDati d = JsonDati::parse(giornata(m, data, true).uscita);
    for (const JsonDati& t : d.at("turni"))
        if (t.at("codice") == turno) return t;
    return nullptr;
}

}  // namespace kzero::prove::turni

// --- I comandi dei turni sul pacchetto in memoria --------------------------------------------------------------------------------------------------------------------
namespace kzero::prove::turni {

inline Passo passo_turno(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const std::vector<std::string>& righe = {}, const char* data = "2026-10-01") {
    kzero::api::Parametri p = par(data);
    if (f) f(p);
    const kzero::api::TurnoSu x = kzero::api::turno_su(*kzero::api::trova_comando(comando), p, lettura(m), righe);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
inline std::string errore_turno(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const std::vector<std::string>& righe = {}, const char* data = "2026-10-01") {
    return errore([&] { passo_turno(m, comando, f, righe, data); });
}
inline JsonDati uscita_json(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const std::vector<std::string>& righe = {}, const char* data = "2026-10-01") {
    return JsonDati::parse(passo_turno(m, comando, [&](auto& p) { if (f) f(p); p.formato = kzero::api::Formato::Json; }, righe, data).uscita);
}
inline kzero::api::Risultato elenco_turni(const PacchettoInMemoria& m, const Cambia& f = {}, bool json = false, kzero::api::Visibilita mostra = {false, false}) {
    kzero::api::Parametri p;
    p.argomenti = {"prova"};
    if (f) f(p);
    p.formato = json ? kzero::api::Formato::Json : kzero::api::Formato::Testo;
    p.includi_dati_personali = mostra.personali;
    p.includi_dati_particolari = mostra.particolari;
    kzero::api::accesso::LetturaPerComando lc;
    lc.lettura = lettura(m);
    lc.visibilita = {true, true};
    return kzero::api::turni_su(*kzero::api::trova_comando("turni"), p, std::move(lc));
}
// I parametri scritti come sulla riga di comando: "--turno T-X --dal 2027-02-01 --giorni "martedi, giovedi" --accetta-errori".
inline Cambia riga(const std::string& t) {
    return [t](kzero::api::Parametri& p) {
        std::vector<std::string> v;
        std::string x;
        bool dentro = false, c_e = false;
        for (char c : t + " ") {
            if (c == '"') {
                dentro = !dentro;
                c_e = true;
            } else if (c == ' ' && !dentro) {
                if (!x.empty() || c_e) v.push_back(x);
                x.clear();
                c_e = false;
            } else {
                x += c;
            }
        }
        for (std::size_t i = 0; i < v.size(); ++i) {
            const std::string& n = v[i];
            const auto valore = [&]() -> const std::string& { return v.at(++i); };
            if (n == "--turno") p.turno = valore();
            else if (n == "--dal") p.dal = giorno(valore());
            else if (n == "--al") p.al = giorno(valore());
            else if (n == "--giorni") p.giorni = valore();
            else if (n == "--versione") p.versione = std::stoi(valore());
            else if (n == "--copia") p.copia = valore();
            else if (n == "--azienda") p.azienda = valore();
            else if (n == "--ruolo") p.ruolo = valore();
            else if (n == "--data") p.data = giorno(valore());
            else if (n == "--togli") p.togli = true;
            else if (n == "--accetta-errori") p.accetta_errori = true;
            else if (n == "--includi-dati-personali") p.includi_dati_personali = true;
            else if (n == "--includi-dati-particolari") p.includi_dati_particolari = true;
            else throw std::logic_error("parametro non previsto: " + n);
        }
    };
}
// La versione del turno quel giorno (0: il turno non c'e').
inline int versione_del(const Lettura& l, const std::string& turno, Day d) {
    const Index idx(l.pacchetto);
    const Shift* s = idx.shift(turno);
    int quale = 0;
    if (!s || s->closed_on(d)) return 0;
    for (const ShiftVersion& v : s->versions)
        if (const Calendar* k = idx.calendar(v.calendar.code); v.covers(d) && calendar_active(*k, d, idx)) {
            if (quale) throw std::logic_error("il " + text_from_day(d) + " ha due versioni");
            quale = v.number;
        }
    return quale;
}

}  // namespace kzero::prove::turni
