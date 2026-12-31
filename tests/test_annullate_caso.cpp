// K-Zero - la prova a caso del K-048 (semi fissi): interruzioni, conferme, preavvisi, turni e linee, uno dopo l'altro, anche con il posto occupato. Dopo ognuno, giorno per giorno:
// - una corsa annullata si vede in ogni turno che la contiene, nel piano e in kzero giornata;
// - rimettere una corsa non fa mai nascere un errore nei dati, e quello che resta "da riorganizzare" non si puo' davvero rimettere;
// - un preavviso non cambia nessun numero.
// Alla fine si toglie tutto, e ogni uscita e' uguale a quella di prima. Un errore interno (uscita 3) e' sempre un fallimento. Dati inventati.
#include <random>

#include "annullate_prove.hpp"
#include "linee.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;

namespace {

const Day kDal = giorno("2027-01-29"), kAl = giorno("2027-02-19");

class ACaso {
public:
    explicit ACaso(std::uint32_t seme) : caso_(seme), m_(mattina()) {
        const char* vedi[] = {"resta", "tolta"};
        const char* ora[] = {"solito", "dopo"};
        const char* senza[] = {"viene", "non_viene"};
        if (seme % 4) m_ = azienda(m_, {{"come_si_vede", vedi[n(2)]}, {"orario_autista", ora[n(2)]}, {"senza_corse", senza[n(2)]}});
        inizio_ = m_;
    }
    void vai(int passi) {
        for (int k = 0; k < passi && !::testing::Test::HasFatalFailure(); ++k) uno(k);
        togli_tutto();
        confronta();
    }
    std::map<std::string, int> riusciti;

private:
    int n(int quanti) { return static_cast<int>(caso_() % static_cast<std::uint32_t>(quanti)); }
    std::string data(int da, int quanti) { return text_from_day(kDal + da + n(quanti)); }
    std::string corsa() { return "CL-00000" + std::to_string(1 + n(4)); }
    std::vector<std::pair<std::string, const LineInterruption*>> interruzioni(const Lettura& l) const {
        std::vector<std::pair<std::string, const LineInterruption*>> v;
        for (const LineTrip& t : l.pacchetto.line_register.trips)
            for (const LineInterruption& i : t.interruptions) v.push_back({t.code, &i});
        return v;
    }

    static int errori_nei_dati(const Lettura& l) {
        const std::vector<Problem> v = check_package(l.pacchetto);
        return static_cast<int>(std::count_if(v.begin(), v.end(), [](const Problem& p) {
            const kzero::api::DefinizioneControllo& d = kzero::api::definizione_controllo(p.check);
            return d.livello == kzero::api::Livello::Errore && !d.piano;
        }));
    }
    // Lancia un comando; un rifiuto va bene, un errore interno no.
    bool lancia(const std::string& comando, const std::function<Passo()>& f) {
        try {
            Passo p = f();
            m_ = std::move(p.m);
            uscita_ = std::move(p.uscita);
            ++riusciti[comando];
            return true;
        } catch (const kzero::api::ErroreKZero& e) {
            if (e.definizione().uscita == kzero::api::CodiceUscita::ErroreInterno) ADD_FAILURE() << comando << ": " << e.messaggio();
        } catch (const std::exception& e) {
            ADD_FAILURE() << comando << ": " << e.what();
        }
        return false;
    }
    void uno(int k) {   // i primi annullano, e due volte almeno si occupa un posto e si rimette la corsa: poi a caso
        const bool occupa = k == 4 || k == 9;
        const char* oggi = "2027-01-28";
        const Lettura l = lettura(m_);
        const PacchettoInMemoria prima = m_;
        const int errori = errori_nei_dati(l);
        const auto v = interruzioni(l);
        const int quale = k < 3 ? 0 : occupa ? 6 : n(12);
        if (quale <= 2) {
            std::string c = corsa();
            if (n(3) == 0) c += ";" + corsa();
            const std::string dal = data(0, 14), al = n(5) ? text_from_day(*day_from_text(dal) + n(6)) : "";
            Righe r = {"motivo: Neve", "confermata da: mail del committente", "confermata il: 2027-01-28 08:00"};
            if (n(4) == 0) r.push_back(n(2) ? "orario autista: dopo" : "orario autista: solito");
            if (n(4) == 0) r.push_back(n(2) ? "senza corse: non viene" : "senza corse: viene");
            if (lancia("interrompi-corse", [&] { return passo(m_, "interrompi-corse", corse(c, dal.c_str(), al.c_str(), "committente"), r, oggi); })) {
                EXPECT_LE(errori_nei_dati(lettura(m_)), errori) << problemi(controlla(m_));   // annullare, con qualunque scelta, non fa mai nascere un errore
            }
        } else if (quale <= 4 && !v.empty()) {   // la corsa torna, tutta o in parte
            const auto& [c, i] = v[static_cast<std::size_t>(n(static_cast<int>(v.size())))];
            const std::string dal = text_from_day(i->from), al = text_from_day(i->from + n(4));
            const int come = n(3);
            const std::string comando = come == 0 ? "togli-interruzione" : come == 1 ? "chiudi-interruzione" : "correggi-interruzione";
            torna(comando, corse(c, dal.c_str(), come == 1 ? al.c_str() : ""), come == 2 ? Righe{n(2) ? "al: " + al : "dal: " + al} : Righe{}, oggi);
        } else if (quale == 5 && !v.empty()) {   // annullata di nuovo, o per altri giorni
            const auto& [c, i] = v[static_cast<std::size_t>(n(static_cast<int>(v.size())))];
            const std::string dal = text_from_day(i->from), al = text_from_day(i->from + 1 + n(6)), codice = c;
            lancia("correggi-interruzione", [&] {
                return passo(m_, "correggi-interruzione", corse(codice, dal.c_str()), {"al: " + al, "confermata da: telefonata", "confermata il: 2027-01-28 09:00"}, oggi);
            });
        } else if (quale == 6 || quale == 7) {   // un turno di un giorno che puo' occupare un mezzo o una persona
            const std::string t = "T-CASO-" + std::to_string(++turni_);
            std::string g = data(0, 18), mezzo = "ALFA-" + std::vector<std::string>{"08", "09", "10", "11"}[static_cast<std::size_t>(n(4))];
            std::string ore = std::vector<std::string>{"06:05-06:20", "06:50-07:05", "09:05-09:20", "10:05-10:15", "12:00-12:30"}[static_cast<std::size_t>(n(5))];
            std::string occupata, da_quando;
            if (!v.empty() && (occupa || n(4))) {   // quasi sempre proprio sul posto di una corsa annullata, il suo primo giorno: mezzo e ore
                const auto& [c, i] = v[static_cast<std::size_t>(n(static_cast<int>(v.size())))];
                occupata = c;
                da_quando = text_from_day(i->from);
                g = text_from_day(i->from);
                mezzo = c == "CL-000003" ? "ALFA-09" : c == "CL-000004" ? "ALFA-10" : "ALFA-08";
                ore = c == "CL-000001" ? "06:05-06:20" : c == "CL-000002" ? "07:30-07:40" : c == "CL-000003" ? "09:05-09:20" : "10:05-10:15";
            }
            if (lancia("nuovo-turno", [&] {
                    return passo_turno(m_, "nuovo-turno", riga("--turno " + t + " --azienda ALFA --ruolo autista --dal " + g + " --al " + g),
                                       {"calendario: CAL-LV-FER", "mezzo: " + mezzo, "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / " + ore}, oggi);
                })) {
                EXPECT_LE(errori_nei_dati(lettura(m_)), errori);
                if (!occupata.empty() && (occupa || n(4))) torna("togli-interruzione", corse(occupata, da_quando.c_str()), {}, oggi);   // e subito la si rimette
            }
        } else if (quale == 8) {   // un turno cambiato per un giorno
            const std::string g = data(0, 18), t = n(2) ? "T-SOLO" : "T-PROVA";
            const std::string r = std::vector<std::string>{"aggiungi attivita: PULIZIA / F-STAZIONE / 09:05-09:20", "mezzo: da assegnare", "nota: cambio di prova"}[static_cast<std::size_t>(n(3))];
            lancia("cambia-turno", [&] { return passo_turno(m_, "cambia-turno", riga("--turno " + t + " --dal " + g + " --al " + g), {r}, oggi); });
        } else if (quale == 9) {
            const std::string c = n(3) ? corsa() : "C-AM-1", dal = data(0, 14), al = text_from_day(*day_from_text(dal) + n(4));
            if (lancia("nuovo-preavviso", [&] { return passo_preavviso(m_, "nuovo-preavviso", prende("corse", c, dal.c_str(), al.c_str()), {"motivo: Domani neve"}, oggi); })) {
                nessun_numero_cambia(prima);
            }
        } else if (quale == 10 && !l.pacchetto.notices.notices.empty()) {
            const std::string q = std::to_string(l.pacchetto.notices.notices[static_cast<std::size_t>(n(static_cast<int>(l.pacchetto.notices.notices.size())))].number);
            const bool toglie = n(2) == 0;
            if (lancia(toglie ? "togli-preavviso" : "correggi-preavviso", [&] {
                    return toglie ? passo_preavviso(m_, "togli-preavviso", numero(q), {}, oggi) : passo_preavviso(m_, "correggi-preavviso", numero(q), {"motivo: Frana"}, oggi);
                })) {
                nessun_numero_cambia(prima);
            }
        } else {   // le linee: una deviazione, o una data aggiunta
            const std::string c = corsa(), g = data(0, 18);
            if (n(2)) lancia("nuova-deviazione", [&] { return passo(m_, "nuova-deviazione", dev(g.c_str(), g.c_str(), c.c_str()), {"motivo: Lavori", "testo esposto: DEVIATA"}, oggi); });
            else lancia("aggiungi-date-corsa", [&] { return passo(m_, "aggiungi-date-corsa", date(g.c_str(), c.c_str()), {"motivo: Fiera"}, oggi); });
        }
        si_vedono_tutte();
    }
    // Dei giorni ridati alla corsa: mai un errore nuovo nei dati.
    void torna(const std::string& comando, const Cambia& f, const Righe& r, const char* oggi) {
        const int errori = errori_nei_dati(lettura(m_));
        if (!lancia(comando, [&] { return passo(m_, comando, f, r, oggi); })) return;
        EXPECT_LE(errori_nei_dati(lettura(m_)), errori) << comando << "\n" << problemi(controlla(m_));
        if (contiene(uscita_, "DA RIORGANIZZARE")) ++riusciti["con il posto occupato"];
        ripetuto_resta_uguale(oggi);
    }
    // Ripetere il ritorno di quello che e' rimasto "da riorganizzare" lo lascia dov'e': niente di libero resta annullato.
    void ripetuto_resta_uguale(const char* oggi) {
        const Lettura l = lettura(m_);
        for (const auto& [c, i] : interruzioni(l)) {
            if (!i->to_reorganize) continue;
            const std::string dal = text_from_day(i->from), codice = c;
            const PacchettoInMemoria di_nuovo = passo(m_, "togli-interruzione", corse(codice, dal.c_str()), {}, oggi).m;
            EXPECT_EQ(documento(di_nuovo, "linee.json").at("corse"), documento(m_, "linee.json").at("corse")) << codice << " " << dal;
        }
    }
    void nessun_numero_cambia(const PacchettoInMemoria& prima) {
        const std::string g = data(0, 18);
        const auto numeri = [&](const PacchettoInMemoria& m) {
            const DelGiorno d(m, g.c_str());
            std::string t;
            for (const ShiftDay& s : d.turni) t += s.shift->code + " " + cosa_fa(s) + " " + std::to_string(loaded_km(s)) + " " + std::to_string(empty_km(s)) + "\n";
            return t;
        };
        EXPECT_EQ(numeri(m_), numeri(prima)) << g;
        const std::vector<Problem> a = check_package(lettura(m_).pacchetto), b = check_package(lettura(prima).pacchetto);
        EXPECT_EQ(a.size(), b.size());
    }
    // In ogni turno che la contiene, ogni corsa di linea che quel giorno girerebbe e non gira.
    void si_vedono_tutte() {
        const Lettura l = lettura(m_);
        const Planner piano(l.pacchetto);
        const Index& idx = piano.index();
        std::map<Code, std::map<Day, Code>> ferme;   // elemento -> giorno -> corsa di linea; dalla regola del registro, non dal nucleo delle annullate
        for (const LineTrip& t : l.pacchetto.line_register.trips) {
            const LineDays regola(t, idx);
            for (Day d = kDal; d <= kAl; ++d)
                if (const LineDay x = regola.on(d); x.would_run() && x.interruption) ferme[x.deviation ? x.deviation->trip : x.version->trip][d] = t.code;
        }
        const Day guardato = kDal + n(static_cast<int>(kAl - kDal));
        const bool si_legge = errori_nei_dati(l) == 0;
        const std::string giorno_ = text_from_day(guardato), tutto = si_legge ? "\n" + giornata(m_, giorno_.c_str(), true).uscita : "";
        for (Day d = kDal; d <= kAl; ++d) {
            const std::vector<ShiftDay> plan = piano.day(d);
            for (const Shift& s : l.pacchetto.shifts) {
                const ShiftVersion* v = piano.version_on(s, d);
                if (!v) continue;
                for (const ShiftItem& i : v->items) {
                    if (!i.is_trip || !ferme.count(i.trip.trip.code) || !ferme[i.trip.trip.code].count(d)) continue;
                    const auto sd = std::find_if(plan.begin(), plan.end(), [&](const ShiftDay& x) { return x.shift == &s; });
                    ASSERT_NE(sd, plan.end()) << s.code << " " << text_from_day(d);
                    const auto e = std::find_if(sd->items.begin(), sd->items.end(), [&](const PlannedItem& x) { return x.item == &i; });
                    ASSERT_NE(e, sd->items.end()) << s.code << " " << text_from_day(d);
                    EXPECT_TRUE(e->cancelled) << s.code << " " << text_from_day(d);
                    if (d != guardato || !si_legge) continue;
                    const JsonDati j = JsonDati::parse(tutto);
                    const auto x = std::find_if(j.at("turni").begin(), j.at("turni").end(), [&](const JsonDati& y) { return y.at("codice") == s.code; });
                    ASSERT_NE(x, j.at("turni").end()) << s.code << " " << giorno_;
                    EXPECT_TRUE(contiene(x->at("annullate").dump(), i.trip.trip.code));
                    const std::string t = giornata_testo(m_, giorno_.c_str(), s.code);
                    EXPECT_TRUE(contiene(t, "NON SI FA") || contiene(t, "DA RIORGANIZZARE")) << t;
                }
            }
        }
    }
    void togli_tutto() {
        const char* oggi = "2027-01-28";
        for (int giro = 0; giro < 60; ++giro) {
            const Lettura l = lettura(m_);
            bool uno = false;
            const auto prova = [&](const std::string& comando, const std::function<Passo()>& f) { uno = uno || lancia(comando, f); };
            for (const TripNotice& x : l.pacchetto.notices.notices)
                if (!uno) prova("togli-preavviso", [&] { return passo_preavviso(m_, "togli-preavviso", numero(std::to_string(x.number)), {}, oggi); });
            for (const Shift& s : l.pacchetto.shifts) {
                if (uno) break;
                if (s.code.rfind("T-CASO-", 0) == 0) prova("togli-turno", [&] { return passo_turno(m_, "togli-turno", riga("--turno " + s.code), {}, oggi); });
                else if (s.code == "T-SOLO" || s.code == "T-PROVA")
                    for (const ShiftVersion& v : s.versions)
                        if (!uno && v.number > 1) prova("togli-turno", [&] { return passo_turno(m_, "togli-turno", riga("--turno " + s.code + " --versione " + std::to_string(v.number)), {}, oggi); });
            }
            for (const LineTrip& t : l.pacchetto.line_register.trips) {
                for (const LineExtraDay& e : t.extra_days)
                    if (!uno) prova("togli-date-corsa", [&] { return passo(m_, "togli-date-corsa", date(text_from_day(e.date).c_str(), t.code.c_str()), {}, oggi); });
                for (const LineDeviation& d : t.deviations)
                    if (!uno) prova("togli-deviazione", [&] { return passo(m_, "togli-deviazione", quale(d.number, "", false, t.code.c_str()), {}, oggi); });
            }
            for (const auto& [c, i] : interruzioni(l)) {
                const std::string codice = c, dal = text_from_day(i->from);
                if (!uno) prova("togli-interruzione", [&] { return passo(m_, "togli-interruzione", corse(codice, dal.c_str()), {}, oggi); });
            }
            if (!uno) break;
        }
        const Lettura l = lettura(m_);
        EXPECT_TRUE(interruzioni(l).empty());
        EXPECT_TRUE(l.pacchetto.notices.notices.empty());
    }
    void confronta() {
        for (Day d = kDal; d <= kAl; d += 3) {
            const std::string g = text_from_day(d);
            EXPECT_EQ(giornata(m_, g.c_str(), true).uscita, giornata(inizio_, g.c_str(), true).uscita) << g;
            EXPECT_EQ(giornata(m_, g.c_str()).uscita, giornata(inizio_, g.c_str()).uscita) << g;
        }
        EXPECT_EQ(leggi(m_, "controlla", {}).uscita, leggi(inizio_, "controlla", {}).uscita);
        const auto ore = [](auto& p) { p.dal = kDal; p.al = kAl; p.persona = "P-X"; };
        EXPECT_EQ(leggi(m_, "ore", ore, true).uscita, leggi(inizio_, "ore", ore, true).uscita);
    }

    std::mt19937 caso_;
    PacchettoInMemoria m_, inizio_;
    std::string uscita_;
    int turni_ = 0;
};

}  // namespace

class AnnullateACaso : public ::testing::TestWithParam<int> {};
TEST_P(AnnullateACaso, TuttoSiVedeETorna) {
    ACaso c(static_cast<std::uint32_t>(4800 + GetParam()));
    c.vai(20);
    if (std::getenv("KZERO_VEDI"))
        for (const auto& [k, q] : c.riusciti) std::cout << GetParam() << " " << k << " " << q << "\n";
    EXPECT_GT(c.riusciti["interrompi-corse"], 1);
    EXPECT_GT(c.riusciti["con il posto occupato"], 0);   // la prova fa anche i ritorni con il posto occupato
}
INSTANTIATE_TEST_SUITE_P(Semi, AnnullateACaso, ::testing::Range(0, 6));
