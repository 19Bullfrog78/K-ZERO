#pragma once
// K-Zero - strumenti delle prove della corsa annullata che torna (K-048): i giorni occupati, gli allarmi, i passi eseguiti come sono scritti. Dati inventati (annullate_prove.hpp).
#include <set>

#include "annullate_prove.hpp"
#include "ritorni.hpp"

namespace kzero::prove::ritorni {

using namespace kzero;
using namespace kzero::prove::annullate;

// Le corse in cui il registro ha un allarme, con i periodi: "CL-000003 2027-02-04/2027-02-04".
inline std::string allarmi(const PacchettoInMemoria& m) {
    std::string t;
    for (const LineTrip& c : lettura(m).pacchetto.line_register.trips)
        for (const LineInterruption& i : c.interruptions)
            if (i.to_reorganize) t += (t.empty() ? "" : "; ") + c.code + " " + text_from_day(i.from) + "/" + (i.to ? text_from_day(*i.to) : "");
    return t;
}
inline std::set<std::string> giorni_fermi(const PacchettoInMemoria& m, const char* corsa) {
    std::set<std::string> out;
    const Lettura l = lettura(m);
    const Index idx(l.pacchetto);
    const LineDays g(*l.pacchetto.line_register.trip(corsa), idx);
    for (Day d = giorno("2026-09-01"); d <= giorno("2027-08-31"); ++d)
        if (const LineDay x = g.on(d); x.would_run() && x.interruption) out.insert(text_from_day(d));
    return out;
}
// Un turno di un giorno solo che occupa il mezzo della corsa delle 09:00 (T-SOLO, ALFA-09), scritto mentre la corsa e' ferma.
inline PacchettoInMemoria occupa(const PacchettoInMemoria& m, const char* data, const char* turno = "T-ALTRO", const char* mezzo = "ALFA-09") {
    return turno_nuovo(m, std::string("--turno ") + turno + " --azienda ALFA --ruolo autista --dal " + data + " --al " + data,
                       {"calendario: CAL-FERIALI", std::string("mezzo: ") + mezzo, "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / 09:10-09:40"});
}
inline const std::string kAttenzione3 = "ATTENZIONE: la corsa CL-000003 \"Delle 9\" delle 09:00 SI DEVE FARE e nessuno la fa, ";

// Nessun errore nuovo nei dati dopo un ritorno; niente di libero resta fermo.
inline void torna_bene(const PacchettoInMemoria& prima, const Passo& p, const std::string& quale) {
    EXPECT_LE(controlla(p.m).errori_nei_dati, controlla(prima).errori_nei_dati) << quale << "\n" << problemi(controlla(p.m));
    EXPECT_EQ(controlla(p.m).errori_nei_dati, 0) << quale << "\n" << problemi(controlla(p.m));
}

inline JsonDati uscita_del_ritorno(const PacchettoInMemoria& m, const std::string& corsa, const char* dal = kG, const char* data = "2027-02-01") {
    return JsonDati::parse(passo(m, "togli-interruzione", json(corse(corsa, dal)), {}, data).uscita);
}
inline Righe passi_del_ritorno(const PacchettoInMemoria& m, const std::string& corsa, const char* dal = kG, const char* data = "2027-02-01") {
    return uscita_del_ritorno(m, corsa, dal, data).at("passi").get<Righe>();
}
// Un turno di piu' giorni che occupa il mezzo della corsa delle 09:00 (T-SOLO, ALFA-09).
inline PacchettoInMemoria occupa_a_lungo(const PacchettoInMemoria& m, const char* dal, const char* al, const char* mezzo = "ALFA-09", const char* turno = "T-ALTRO", const std::string& ore = "09:10-09:40",
                                         const std::string& opzioni = "") {
    return turno_nuovo(m, std::string("--turno ") + turno + " --azienda ALFA --ruolo autista --dal " + dal + " --al " + al + opzioni,
                       {"calendario: CAL-LV-FER", std::string("mezzo: ") + mezzo, "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / " + ore});
}
// Le due strade di una lista di passi: liberare il posto, o "oppure ...". Alla fine le corse si rimettono, tutte.
enum class Strada { Libera, Oppure };
inline PacchettoInMemoria segui(PacchettoInMemoria m, const Righe& passi, Strada strada, const std::map<std::string, std::string>& riempi = {}, std::string altro = "",
                                const std::function<PacchettoInMemoria(PacchettoInMemoria, const std::string&)>& a_mano = {}) {
    static const std::regex rimettere("poi rimettere la corsa (CL-[0-9]+): kzero togli-interruzione --corse (CL-[0-9]+) --dal ([0-9-]+)");
    int rimesse = 0;
    for (std::string x : passi) {
        std::smatch q;
        if (std::regex_match(x, q, rimettere)) {
            EXPECT_EQ(q[1], q[2]) << x;
            m = passo(m, "togli-interruzione", corse(q[2], q[3].str().c_str()), {}, "2027-02-01").m;
            ++rimesse;
            continue;
        }
        const auto comincia = [&](const char* con) { return x.rfind(con, 0) == 0; };
        if (strada == Strada::Libera ? comincia("oppure ") : comincia("liberare ") || comincia("togliere ")) continue;   // gli altri passi servono per tutte e due
        EXPECT_EQ(rimesse, 0) << "le corse si rimettono per ultime: " << x;
        // Ogni passo sceglie un turno suo (altro: "T-A;T-B", uno dopo l'altro; l'ultimo vale anche per i passi dopo).
        const std::string scelto = altro.substr(0, altro.find(';'));
        if (x.find("--turno ...") != std::string::npos && altro.find(';') != std::string::npos) altro.erase(0, altro.find(';') + 1);
        for (std::size_t i; (i = x.find("--turno ...")) != std::string::npos;) x.replace(i, 11, "--turno " + scelto);
        const bool comandi = x.find("kzero cambia-turno") != std::string::npos || x.find("kzero correggi-turno") != std::string::npos || x.find("kzero togli-turno") != std::string::npos;
        if (comandi) m = esegui_passo(m, x, riempi);
        if (x.find("assegnazioni.json") != std::string::npos && a_mano) m = a_mano(m, x);
        else EXPECT_TRUE(comandi) << "un passo che la prova non fa: " << x;
    }
    EXPECT_GT(rimesse, 0);
    return m;
}
// Fatti i passi, la corsa gira in tutti quei giorni: un turno da autista la fa, tutta, con una persona e un mezzo; nessun allarme, nessun errore nuovo.
inline void gira_davvero(const PacchettoInMemoria& prima, const PacchettoInMemoria& m, const char* corsa, const std::vector<std::string>& giorni, const std::string& quale) {
    EXPECT_EQ(allarmi(m), "") << quale;
    EXPECT_LE(controlla(m).errori_nei_dati, controlla(prima).errori_nei_dati) << quale << "\n" << problemi(controlla(m));
    const Lettura l = lettura(m);
    const Planner piano(l.pacchetto);
    const LineDays regola(*l.pacchetto.line_register.trip(corsa), piano.index());
    for (const std::string& d : giorni) {
        const LineDay x = regola.on(giorno(d.c_str()));
        ASSERT_TRUE(x.runs()) << quale << " " << d;
        const Code elemento = x.deviation ? x.deviation->trip : x.version->trip;
        std::size_t passaggi = 0;
        for (const ShiftDay& sd : piano.day(giorno(d.c_str())))
            for (const PlannedItem& i : sd.items)
                if (sd.shift->role == ShiftRole::Driver && i.trip && i.trip->code == elemento && i.real()) {
                    passaggi += i.to - i.from;
                    EXPECT_NE(sd.vehicle, nullptr) << quale << " " << d << " " << sd.shift->code;
                    EXPECT_NE(sd.person, nullptr) << quale << " " << d << " " << sd.shift->code;
                }
        EXPECT_EQ(passaggi + 1, piano.index().trip(elemento)->passages.size()) << quale << ": il " << d << " " << elemento << " non la fa nessuno, o non tutta";
    }
}

}  // namespace kzero::prove::ritorni
