#pragma once
// K-Zero - strumenti delle prove delle corse annullate (K-048): il pacchetto di prova in memoria. Dati inventati.
//   CL-000001 06:03-06:27, CL-000002 07:25-07:49, CL-000003 09:00-09:25, CL-000004 10:00-10:27 (con una fermata in mezzo): tutte dalla stazione a Pradello, dal lunedi' al venerdi'.
//   T-PROVA (P-X, ALFA-08): presa 05:40, vuoto, 06:03, vuoto, poi alle 07:10 un viaggio a vuoto dalla rimessa e la corsa delle 07:25. I viaggi a vuoto servono alla loro corsa.
//   T-SOLO (P-Y, ALFA-09): solo la corsa delle 09:00. T-UNO e T-DUE (P-Z e P-W, ALFA-10): la corsa delle 10:00 divisa a meta'.
//   T-ASSISTE: assistente sulla corsa delle 06:03 (P-V).
#include <gtest/gtest.h>

#include <map>
#include <regex>

#include "annullate.hpp"
#include "controlli_catalogo.hpp"
#include "linee_consigli.hpp"
#include "salti_mezzo.hpp"
#include "turni_prove.hpp"

namespace kzero::prove::annullate {

using namespace kzero::prove::turni;
using Righe = std::vector<std::string>;

inline const char* kG = "2027-02-03";    // un mercoledi'
inline const char* kG1 = "2027-02-04";
inline const char* kG2 = "2027-02-05";

// Le righe della conferma, che servono per annullare; con altre righe.
inline Righe confermata(Righe altre = {}) {
    Righe r = {"motivo: Neve", "confermata da: mail del committente", "confermata il: 2027-02-01 17:40"};
    r.insert(r.end(), altre.begin(), altre.end());
    return r;
}
inline Cambia corse(const std::string& quali, const char* dal, const char* al = "", const char* chi = "") {
    return [=](auto& p) {
        p.corse = quali;
        p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
        if (*chi) p.decisa_da = chi;
    };
}
inline Passo ferma_corse(const PacchettoInMemoria& m, const std::string& quali, const char* dal, const char* al = "", Righe altre = {}) {
    return passo(m, "interrompi-corse", corse(quali, dal, al, "committente"), confermata(std::move(altre)), "2027-02-01");
}
inline Passo rimetti(const PacchettoInMemoria& m, const std::string& quali, const char* dal, const char* data = "2027-02-01") {
    return passo(m, "togli-interruzione", corse(quali, dal), {}, data);
}
// Le scelte dell'azienda ALFA (vuote: tolte).
inline PacchettoInMemoria azienda(PacchettoInMemoria m, const JsonDati& scelte, const std::string& quale = "ALFA") {
    cambia(m, "aziende.json", [&](JsonDati& d) {
        d["schema_versione"] = 9;
        for (JsonDati& a : d["aziende"])
            if (a.at("azienda") == quale) a["corse_annullate"] = scelte;
    });
    return m;
}
// Esegue i comandi dei turni scritti in un passo, come li copierebbe chi legge: "kzero cambia-turno --turno T --dal A --al B, con \"x\" e \"y\"; poi lo stesso con --dal C --al D". riempi: cosa
// scrivere al posto dei puntini. Un comando rifiutato e' un errore della prova.
inline PacchettoInMemoria esegui_passo(PacchettoInMemoria m, const std::string& passo_, const std::map<std::string, std::string>& riempi = {}) {
    static const std::regex comando("kzero ((?:cambia|correggi|togli)-turno) (--turno [A-Z][A-Za-z0-9-]*)((?: --versione [0-9]+)?(?: --dal [0-9-]+(?: --al [0-9-]+)?)?(?: --giorni \"[^\"]*\")?)((?:, con| e) \"[^\"]*\"(?: e \"[^\"]*\")*)?"
                                    "((?:(?:; poi lo stesso con|, poi) --dal [0-9-]+ --al [0-9-]+)*)");
    static const std::regex virgolette("\"([^\"]*)\""), date("--dal [0-9-]+ --al [0-9-]+");
    int quanti = 0;
    for (std::sregex_iterator i(passo_.begin(), passo_.end(), comando), fine; i != fine; ++i) {
        const std::string nome = (*i)[1], turno = (*i)[2], con = (*i)[4], poi = (*i)[5];
        Righe righe;
        for (std::sregex_iterator r(con.begin(), con.end(), virgolette); r != fine; ++r) {
            const std::string x = (*r)[1];
            righe.push_back(riempi.count(x) ? riempi.at(x) : x);
        }
        std::vector<std::string> quando = {(*i)[3]};
        for (std::sregex_iterator d(poi.begin(), poi.end(), date); d != fine; ++d) quando.push_back(" " + d->str());
        for (const std::string& q : quando) {
            m = passo_turno(m, nome, riga(turno + q), righe, "2027-02-01").m;
            ++quanti;
        }
    }
    EXPECT_GT(quanti, 0) << "nessun comando nel passo: " << passo_;
    return m;
}
inline PacchettoInMemoria turno_nuovo(const PacchettoInMemoria& m, const std::string& opzioni, const Righe& righe) { return passo_turno(m, "nuovo-turno", riga(opzioni), righe, "2027-02-01").m; }
inline PacchettoInMemoria assegna(PacchettoInMemoria m, const char* data, const std::string& turno, const std::string& persona, const std::string& mezzo = "") {
    cambia(m, "assegnazioni.json", [&](JsonDati& d) {
        JsonDati a = {{"data", data}, {"turno", turno}};
        if (!persona.empty()) a["persona"] = persona;
        if (!mezzo.empty()) a["mezzo"] = mezzo;
        d["assegnazioni"].push_back(a);
    });
    return m;
}

inline const PacchettoInMemoria& mattina() {
    static const PacchettoInMemoria pronto = [] {
        PacchettoInMemoria m = pacchetto_demo();
        cambia(m, "persone.json", [](JsonDati& d) {
            for (const char* c : {"P-X", "P-Y", "P-Z", "P-W", "P-V"}) {
                JsonDati p = per_codice_json(d["persone"], "P-A");
                p["codice"] = c;
                p["nome"] = std::string("Inventato ") + c;
                p.erase("preferenze");
                if (std::string(c) == "P-V") p["ruoli"] = {"assistente"};
                d["persone"].push_back(p);
            }
        });
        cambia(m, "mezzi.json", [](JsonDati& d) {
            for (const char* n : {"08", "09", "10", "11"}) {
                JsonDati v = per_codice_json(d["mezzi"], "ALFA-05");
                v["codice"] = std::string("ALFA-") + n;
                v["targa"] = std::string("AA 1") + n + " AA";
                d["mezzi"].push_back(v);
            }
        });
        const auto linea_nuova = [](int n, const char* nome) { return linea(n, nome); };
        const auto corsa_nuova = [](int n, const char* nome, std::vector<LineStop> fermate) {
            return corsa(n, nome, {versione(1, "2026-09-14", "2027-06-10", {pezzo(line_code(n))}, lun_ven(), std::move(fermate))});
        };
        m = con_registro(m, registro({linea_nuova(1, "La linea delle 6.03"), linea_nuova(2, "La linea delle 7.25"), linea_nuova(3, "La linea delle 9"), linea_nuova(4, "La linea delle 10")},
                                     {corsa_nuova(1, "Delle 6.03", {fermata("06:03", "F-STAZIONE"), fermata("06:27", "F-PRADELLO", 13.5)}),
                                      corsa_nuova(2, "Delle 7.25", {fermata("07:25", "F-STAZIONE"), fermata("07:49", "F-PRADELLO", 13.5)}),
                                      corsa_nuova(3, "Delle 9", {fermata("09:00", "F-STAZIONE"), fermata("09:25", "F-PRADELLO", 13.5)}),
                                      corsa_nuova(4, "Delle 10", {fermata("10:00", "F-STAZIONE"), fermata("10:20", "F-CASTELROVO-ALTO", 8.4), fermata("10:27", "F-PRADELLO", 5.1)})}));
        const std::string al = " --azienda ALFA --ruolo autista --dal 2026-09-14 --al 2027-06-10";
        m = turno_nuovo(m, "--turno T-PROVA" + al,
                        {"calendario: CAL-LV-FER", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PRESA / L-RIMESSA-ALFA / 05:40-05:50",
                         "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / km vuoti 1 / serve a C-CL-000001", "corsa: C-CL-000001",
                         "attivita: VUOTO / F-PRADELLO / verso L-RIMESSA-ALFA / 06:30-06:42 / km vuoti 6,4 / serve a C-CL-000001",
                         "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:10-07:18 / km vuoti 1 / serve a C-CL-000002", "corsa: C-CL-000002",
                         "attivita: VUOTO / F-PRADELLO / verso L-RIMESSA-ALFA / 07:52-08:04 / km vuoti 6,4 / serve a C-CL-000002"});
        m = turno_nuovo(m, "--turno T-SOLO" + al, {"calendario: CAL-FERIALI", "mezzo: ALFA-09", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000003"});
        m = turno_nuovo(m, "--turno T-UNO --accetta-errori" + al, {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-CASTELROVO-ALTO", "corsa: C-CL-000004 / da F-STAZIONE / a F-CASTELROVO-ALTO"});
        // Il mezzo di T-DUE e' un altro: a Castelrovo si cambia mezzo.
        m = turno_nuovo(m, "--turno T-DUE" + al, {"calendario: CAL-FERIALI", "mezzo: ALFA-11", "inizio: F-CASTELROVO-ALTO", "fine: F-PRADELLO", "corsa: C-CL-000004 / da F-CASTELROVO-ALTO / a F-PRADELLO"});
        m = turno_nuovo(m, "--turno T-ASSISTE --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                        {"calendario: CAL-FERIALI", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000001"});
        cambia(m, "servizi_fissi.json", [](JsonDati& d) {
            for (const auto& [t, p] : std::vector<std::pair<const char*, const char*>>{{"T-PROVA", "P-X"}, {"T-SOLO", "P-Y"}, {"T-UNO", "P-Z"}, {"T-DUE", "P-W"}, {"T-ASSISTE", "P-V"}})
                d["servizi_fissi"].push_back({{"codice", std::string("SF-") + t}, {"turno", t}, {"persona", p}, {"calendario", "CAL-FERIALI"}});
        });
        return m;
    }();
    return pronto;
}

// Solo gli errori e i controlli del K-048 e dei salti del mezzo: il demo ha decine di avvisi suoi.
inline std::string problemi(const Controllo& c) {
    std::string t;
    for (const std::string& m : c.messaggi) {
        const kzero::api::DefinizioneControllo* d = nullptr;
        for (const kzero::api::DefinizioneControllo& x : kzero::api::catalogo_controlli())
            if (m.rfind(x.codice + ":", 0) == 0) d = &x;
        if (!d || (d->livello == kzero::api::Livello::Errore && !d->piano) || d->codice >= "K-CTR-251") t += m + "\n";
    }
    return t;
}
// I comandi dei preavvisi (punto 3) sul pacchetto in memoria.
inline Passo passo_preavviso(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const Righe& righe = {}, const char* data = "2027-02-01") {
    kzero::api::Parametri p = par(data);
    if (f) f(p);
    const kzero::api::PreavvisoSu x = kzero::api::preavviso_su(*kzero::api::trova_comando(comando), p, lettura(m), righe);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
inline Cambia prende(const std::string& come, const std::string& quali, const char* dal, const char* al) {   // come: corse, linee, lotto, azienda
    return [=](auto& p) {
        (come == "corse" ? p.corse : come == "linee" ? p.linee : come == "lotto" ? p.lotto : p.azienda) = quali;
        p.dal = giorno(dal);
        p.al = giorno(al);
    };
}
inline Cambia numero(const std::string& n) {
    return [n](auto& p) { p.numeri = n; };
}
inline Passo preavviso(const PacchettoInMemoria& m, const std::string& corse, const char* dal, const char* al, const std::string& motivo = "Domani neve") {
    return passo_preavviso(m, "nuovo-preavviso", prende("corse", corse, dal, al), {"motivo: " + motivo});
}
inline std::string elenco_preavvisi(const PacchettoInMemoria& m, const char* data = "", bool json = false) {
    kzero::api::Parametri p;
    p.argomenti = {"prova"};
    if (*data) p.data = giorno(data);
    p.formato = json ? kzero::api::Formato::Json : kzero::api::Formato::Testo;
    kzero::api::accesso::LetturaPerComando lc;
    lc.lettura = lettura(m);
    lc.visibilita = {true, true};
    return kzero::api::preavvisi_su(*kzero::api::trova_comando("preavvisi"), p, std::move(lc)).uscita;
}

// Il turno di un giorno dal piano; vuoto: quel giorno non c'e'.
struct DelGiorno {
    Lettura l;
    std::unique_ptr<Planner> piano;
    std::vector<ShiftDay> turni;
    DelGiorno(const PacchettoInMemoria& m, const char* data) : l(lettura(m)), piano(new Planner(l.pacchetto)), turni(piano->day(giorno(data))) {}
    const ShiftDay* turno(const std::string& t) const {
        for (const ShiftDay& sd : turni)
            if (sd.shift->code == t) return &sd;
        return nullptr;
    }
};
// "PRESA 05:40-05:50; corsa C-CL-000001 06:03-06:27 [non_si_fa]": quello che il turno fa quel giorno, in ordine.
inline std::string cosa_fa(const ShiftDay& sd) {
    std::string t;
    for (const PlannedItem& i : sd.items) {
        t += (t.empty() ? "" : "; ") + (i.trip ? i.trip->code : i.item->activity.type.code) + " " + text_from_minutes(i.start) + "-" + text_from_minutes(i.end);
        if (i.cancelled) t += " annullata";
        if (i.skipped) t += " saltata";
        if (i.outside) t += " fuori";
    }
    return t;
}
inline std::string cosa_fa(const PacchettoInMemoria& m, const char* data, const std::string& turno) {
    const DelGiorno g(m, data);
    const ShiftDay* sd = g.turno(turno);
    return sd ? cosa_fa(*sd) : "il turno non c'e'";
}
// Il pezzo di giornata (testo) di un turno solo.
inline std::string giornata_testo(const PacchettoInMemoria& m, const char* data, const std::string& turno, kzero::api::Visibilita mostra = {true, true}) {
    const std::string t = giornata(m, data, false, mostra).uscita;
    const std::size_t i = t.find("\n" + turno + " ");
    if (i == std::string::npos) return "";
    std::size_t j = i + 1;
    while ((j = t.find('\n', j)) != std::string::npos && j + 1 < t.size() && (t[j + 1] == ' ' || t[j + 1] == '\n')) ++j;
    return t.substr(i + 1, j == std::string::npos ? j : j - i);
}

}  // namespace kzero::prove::annullate
