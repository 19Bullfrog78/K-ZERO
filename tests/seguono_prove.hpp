#pragma once
// K-Zero - strumenti delle prove dei turni che seguono le linee (K-049): il turno di prova del mandato. Dati inventati.
//   CL-000001 06:03-06:27, dalla stazione a Pradello, con una fermata in mezzo (Castelrovo alto, 06:18), dal lunedi' al venerdi'; le altre come in annullate_prove.hpp.
//   T-PROVA (P-X, ALFA-08): presa 05:40-05:50; vuoto rimessa - stazione 05:50-05:58, serve alla corsa; corsa CL-000001; vuoto Pradello - stazione 06:30-06:42, senza "serve a"; corsa
//   CL-000002 07:25-07:49; vuoto 07:52-08:04. T-SOLO ha solo la CL-000003, T-UNO e T-DUE si dividono la CL-000004 a Castelrovo alto, T-ASSISTE e' un assistente sulla CL-000001.
#include "annullate_prove.hpp"
#include "turni_righe.hpp"
#include "turni_seguono.hpp"

namespace kzero::prove::seguono {

using namespace kzero::prove::annullate;

inline Cambia di_linea(const std::string& corsa, const char* dal = "", const char* al = "", int deviazione = 0, int versione = 0, bool riapri = false) {
    return [=](auto& p) {
        p.corsa = corsa;
        if (*dal) p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
        p.deviazione = deviazione;
        p.versione = versione;
        p.riapri = riapri;
    };
}
inline Passo comando(const PacchettoInMemoria& m, const std::string& nome, const Cambia& f, const Righe& righe = {}, const char* data = "2027-02-01") { return passo(m, nome, f, righe, data); }
inline std::string no(const PacchettoInMemoria& m, const std::string& nome, const Cambia& f, const Righe& righe = {}, const char* data = "2027-02-01") {
    return errore([&] { passo(m, nome, f, righe, data); });
}
inline Passo del_turno(const PacchettoInMemoria& m, const std::string& nome, const std::string& opzioni, const Righe& righe = {}) { return passo_turno(m, nome, riga(opzioni), righe, "2027-02-01"); }
inline Righe con(Righe a, const Righe& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

inline const PacchettoInMemoria& mandato() {
    static const PacchettoInMemoria pronto = [] {
        LineRegister r = lettura(mattina()).pacchetto.line_register;
        corsa_del(r, "CL-000001").versions.front().stops = {fermata("06:03", "F-STAZIONE"), fermata("06:18", "F-CASTELROVO-ALTO", 8.4), fermata("06:27", "F-PRADELLO", 5.1)};
        return del_turno(con_registro(mattina(), r), "correggi-turno", "--turno T-PROVA --versione 1",
                         {"attivita: PRESA / L-RIMESSA-ALFA / 05:40-05:50", "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / km vuoti 1 / serve a C-CL-000001", "corsa: C-CL-000001",
                          "attivita: VUOTO / F-PRADELLO / verso F-STAZIONE / 06:30-06:42 / km vuoti 13,5", "corsa: C-CL-000002",
                          "attivita: VUOTO / F-PRADELLO / verso L-RIMESSA-ALFA / 07:52-08:04 / km vuoti 6,4"})
            .m;
    }();
    return pronto;
}
// Quello che kzero giornata e kzero ore mostrano in quei giorni: per vedere che tutto torna com'era.
inline std::string uscite(const PacchettoInMemoria& m, const std::vector<const char*>& giorni) {
    std::string t;
    for (const char* d : giorni) t += giornata(m, d).uscita + leggi(m, "ore", [&](auto& p) { p.data = giorno(d); }, false).uscita;
    return t;
}
inline void senza_errori(const PacchettoInMemoria& m, const std::string& dove) {
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << dove << "\n" << problemi(c);
}
// Gli elementi del turno nella giornata, come li mostra kzero giornata.
inline std::vector<JsonDati> nella_giornata_di(const PacchettoInMemoria& m, const char* data, const std::string& turno) {
    const JsonDati t = nella_giornata(m, data, turno);
    return t.is_null() ? std::vector<JsonDati>() : t.at("elementi").get<std::vector<JsonDati>>();
}
inline JsonDati elementi(const PacchettoInMemoria& m, const std::string& turno, int numero = 1) {
    JsonDati d = documento(m, "turni.json");
    return versione(per_codice_json(d["turni"], turno), numero).at("elementi");
}

// Le scelte dell'azienda, aziende.json versione 9. minimo -1: non scritto.
inline PacchettoInMemoria azienda(const PacchettoInMemoria& m, int minimo, const Righe& si_adattano = {"ATTESA", "SOSTA"}) {
    PacchettoInMemoria x = m;
    cambia(x, "aziende.json", [&](JsonDati& d) {
        d["schema_versione"] = 9;
        JsonDati& a = d["aziende"][0];
        a.erase("minuti_prima_della_partenza");
        if (minimo >= 0) a["minuti_prima_della_partenza"] = minimo;
        for (JsonDati& t : a["attivita"]) {
            t.erase("si_adatta_alla_corsa");
            if (std::count(si_adattano.begin(), si_adattano.end(), t.at("codice").get<std::string>())) t["si_adatta_alla_corsa"] = true;
        }
    });
    return x;
}
// I comandi dei turni pronti in un messaggio, come sono scritti: "kzero cambia-turno --turno T --dal A --al B, con "fine: X" e "...""; "; poi lo stesso con --dal C --al D".
struct Pronto {
    std::string comando, opzioni;
    Righe righe;
};
inline std::vector<Pronto> comandi_pronti(const std::string& testo) {
    static const std::regex uno("kzero (cambia-turno|correggi-turno) (--turno [^,;)\"]*(?:\"[^\"]*\")?), con ((?:\"[^\"]*\"(?: e (?=\"))?)+)((?:(?:; poi lo stesso con|, poi) --dal [0-9-]+(?: --al [0-9-]+)?)*)"), virgolette("\"([^\"]*)\""),
        ancora("--dal [0-9-]+(?: --al [0-9-]+)?");
    std::vector<Pronto> v;
    for (std::sregex_iterator i(testo.begin(), testo.end(), uno), fine; i != fine; ++i) {
        Pronto p{(*i)[1], (*i)[2], {}};
        const std::string righe = (*i)[3], coda = (*i)[4];
        for (std::sregex_iterator k(righe.begin(), righe.end(), virgolette); k != fine; ++k) p.righe.push_back((*k)[1]);
        v.push_back(p);
        for (std::sregex_iterator k(coda.begin(), coda.end(), ancora); k != fine; ++k) {
            p.opzioni = p.opzioni.substr(0, p.opzioni.find("--dal")) + k->str();
            v.push_back(p);
        }
    }
    return v;
}
inline PacchettoInMemoria segui_la_strada(PacchettoInMemoria m, const std::string& testo) {
    for (const Pronto& p : comandi_pronti(testo)) m = del_turno(m, p.comando, p.opzioni, p.righe).m;
    return m;
}

}  // namespace kzero::prove::seguono
