// K-Zero - la prova a caso del K-049 (semi fissi): linee, deviazioni, versioni, interruzioni e turni, uno dopo l'altro. Dopo ogni comando delle linee riuscito, giorno per giorno:
// - una corsa che gira o e' annullata, e che prima era in un turno, e' nello stesso turno, se quel giorno il turno c'e' e se nessuno ha scritto "non la fa" (o, tornata quella di sempre, nel turno che l'ha gia');
// - nessun errore nuovo nei dati;
// - togliendo un'interruzione la corsa torna con chi la fa.
// Le righe di ogni rifiuto, eseguite come sono scritte, arrivano in fondo. Alla fine si toglie tutto, e giornata, ore e turni sono uguali a prima. Un'uscita 3 e' sempre un fallimento.
// Anche i comandi sui turni pronti nei rifiuti (il capo del turno, le ore solo per quei giorni) si fanno come sono scritti, e poi si ripete il comando della linea.
// I semi cambiano la base: i due pezzi della corsa delle 10 con un mezzo solo, o con un'attivita' al punto di cambio, il minimo dell'azienda, un'attesa in fermata, un'assegnazione del singolo giorno, una persona con una fascia oraria, un turno anche del sabato. Dati inventati.
#include <random>

#include "giorni_corse.hpp"
#include "seguono_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const Day kDal = giorno("2027-02-01"), kAl = giorno("2027-03-19");
const char* kOggi = "2027-01-28";

PacchettoInMemoria base(std::uint32_t seme) {
    PacchettoInMemoria m = mandato();
    cambia(m, "aziende.json", [&](JsonDati& d) {
        d["schema_versione"] = 9;
        if (seme % 3) d["aziende"][0]["minuti_prima_della_partenza"] = seme % 3 == 1 ? 3 : 0;
    });
    if (seme % 2) m = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"aggiungi attivita: ATTESA / F-STAZIONE / 05:58-06:03"}).m;
    if (seme % 5 < 3) m = del_turno(m, "correggi-turno", "--turno T-DUE --versione 1", {"mezzo: ALFA-10"}).m;   // T-UNO finisce, e T-DUE comincia, al punto di cambio
    if (seme % 5 == 1) m = del_turno(m, "correggi-turno", "--turno T-DUE --versione 1", {"aggiungi attivita: A-PIEDI / F-CASTELROVO-ALTO / verso F-CASTELROVO-ALTO / 10:05-10:15"}).m;
    if (seme % 4 == 1) m = assegna(m, "2027-02-16", "T-SOLO", "P-Y");
    if (seme % 4 == 2)
        cambia(m, "persone.json", [](JsonDati& d) {
            per_codice_json(d["persone"], "P-Y")["disponibilita"] = JsonDati::parse(R"([{"giorni":["lunedi","martedi","mercoledi","giovedi","venerdi"],"dalle":"08:58","alle":"20:00"}])");
        });
    if (seme % 4 == 3)
        m = del_turno(m, "nuovo-turno", "--turno T-SETTIMANA --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                      {"calendario: CAL-FERIALI", "inizio: F-STAZIONE", "fine: F-PRADELLO", "attivita: PULIZIA / F-STAZIONE / 08:30-08:40", "corsa: C-CL-000003", "attivita: PULIZIA / F-PRADELLO / 11:00-11:30"}).m;
    return m;
}

class ACaso {
public:
    explicit ACaso(std::uint32_t seme) : caso_(seme), m_(base(seme)), inizio_(m_) {}
    void vai(int passi) {
        for (int k = 0; k < passi && !::testing::Test::HasFatalFailure(); ++k) uno(k);
        togli_tutto();
        if (base_cambiata_) return;
        for (Day d = kDal; d <= kAl; d += 4) {
            const std::string g = text_from_day(d);
            EXPECT_EQ(giornata(m_, g.c_str(), true).uscita, giornata(inizio_, g.c_str(), true).uscita) << g << storia_;
        }
        const auto ore = [](auto& p) { p.dal = kDal; p.al = kAl; p.persona = "P-X"; };
        EXPECT_EQ(leggi(m_, "ore", ore, true).uscita, leggi(inizio_, "ore", ore, true).uscita) << storia_;
        for (const char* t : {"T-PROVA", "T-SOLO", "T-UNO", "T-DUE", "T-ASSISTE"}) EXPECT_EQ(elementi(m_, t), elementi(inizio_, t)) << t << storia_;
    }
    std::map<std::string, int> riusciti;

private:
    int n(int quanti) { return static_cast<int>(caso_() % static_cast<std::uint32_t>(quanti)); }
    std::string data(int da, int quanti) { return text_from_day(kDal + da + n(quanti)); }

    static int errori_nei_dati(const Lettura& l) {
        const std::vector<Problem> v = check_package(l.pacchetto);
        return static_cast<int>(std::count_if(v.begin(), v.end(), [](const Problem& p) {
            const kzero::api::DefinizioneControllo& d = kzero::api::definizione_controllo(p.check);
            return d.livello == kzero::api::Livello::Errore && !d.piano;
        }));
    }
    // Chi fa ogni corsa di linea, giorno per giorno (anche annullata).
    using Chi = std::map<std::pair<Code, Day>, std::set<Code>>;
    struct Foto {
        Chi chi;
        std::set<std::pair<Code, Day>> ci_sono;   // i turni che quel giorno hanno una versione
    };
    static Foto foto(const PacchettoInMemoria& m) {
        Foto f;
        const Lettura l = lettura(m);
        const Planner piano(l.pacchetto);
        for (const LineTrip& t : l.pacchetto.line_register.trips)
            for (const auto& [d, di_chi] : line_trip_owners(t, piano.index())) {
                if (d < kDal || d > kAl) continue;
                for (const Shift& s : l.pacchetto.shifts)
                    if (const ShiftVersion* v = piano.version_on(s, d)) {
                        f.ci_sono.insert({s.code, d});
                        for (const Code& c : di_chi)
                            if (version_uses_trip(*v, c)) f.chi[{t.code, d}].insert(s.code);
                    }
            }
        return f;
    }

    struct Esito {
        bool riuscito = false;
        std::string rifiuto;
    };
    Esito lancia(const std::string& comando, const std::function<Passo()>& f) {
        try {
            m_ = f().m;
            ++riusciti[comando];
            storia_ += "\n  " + comando;
            return {true, ""};
        } catch (const kzero::api::ErroreKZero& e) {
            if (e.definizione().uscita == kzero::api::CodiceUscita::ErroreInterno) ADD_FAILURE() << comando << ": " << e.messaggio() << storia_;
            if (std::getenv("KZERO_VEDI")) std::cout << "NO " << comando << " " << e.definizione().codice << ": " << e.messaggio().substr(0, 230) << "\n";
            return {false, e.definizione().codice + ": " + e.messaggio()};
        } catch (const std::exception& e) {
            ADD_FAILURE() << comando << ": " << e.what() << storia_;
        }
        return {};
    }
    // I comandi sui turni pronti nel rifiuto, come sono scritti; poi le righe da non ripetere, e quelle che nominano una versione del turno.
    void prima_i_turni(const std::string& comando, const std::vector<Pronto>& pronti, const std::string& rifiuto, Righe& righe) {
        for (const Pronto& p : pronti) {
            const Esito e = lancia(p.comando, [&] { return passo_turno(m_, p.comando, riga(p.opzioni), p.righe, kOggi); });
            EXPECT_TRUE(e.riuscito) << comando << ": la strada non si puo' fare: " << p.comando << " " << p.opzioni << "\n" << e.rifiuto << "\n" << rifiuto << storia_;
            if (contiene(p.opzioni, "--versione 1") && p.comando == "correggi-turno") base_cambiata_ = true;   // non si puo' piu' togliere
        }
        ++riusciti[contiene(rifiuto, "da un'altra parte, prima") ? "il capo del turno" : "le ore solo per quei giorni"];
        static const std::regex senza("senza (?:la riga|le righe) ([0-9 e]+[0-9]|[0-9])"), numero("[0-9]+"), versione(" versione [0-9]+:");
        std::smatch q;
        if (std::regex_search(rifiuto, q, senza)) {
            const std::string quali = q[1];
            std::set<int, std::greater<int>> via;
            for (std::sregex_iterator i(quali.begin(), quali.end(), numero), fine; i != fine; ++i) via.insert(std::stoi(i->str()));
            for (const int k : via) righe.erase(righe.begin() + (k - 1));
        }
        if (!contiene(rifiuto, "senza \"versione N\"")) return;
        Righe altre;
        for (const std::string& r : righe)
            if (const std::string x = std::regex_replace(r, versione, ":"); std::find(altre.begin(), altre.end(), x) == altre.end()) altre.push_back(x);
        righe = altre;
    }
    // Un comando delle linee che i turni seguono. Se si ferma, si fa quello che dice, con le sue parole: la proposta, o "non la fa" per chi non torna.
    bool segue(const std::string& comando, const Cambia& f, Righe righe) {
        const Foto prima = foto(m_);
        const int errori = errori_nei_dati(lettura(m_));
        std::set<std::string> non_la_fanno;
        Esito e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
        const bool proposta = n(3) > 0;
        if (!e.riuscito) ++riusciti["fermato, " + e.rifiuto.substr(0, 9)];
        for (int giro = 0; giro < 8 && !e.riuscito && (contiene(e.rifiuto, "K-ERR-083") || contiene(e.rifiuto, "Linee e turni non scritti") || contiene(e.rifiuto, "e la riga cambierebbe anche quelli")); ++giro) {
            const Righe erano = righe;
            if (const std::vector<Pronto> pronti = comandi_pronti(e.rifiuto); !pronti.empty() && (n(4) || contiene(e.rifiuto, "e la riga cambierebbe anche quelli"))) {
                prima_i_turni(comando, pronti, e.rifiuto, righe);
                e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
                continue;
            }
            static const std::regex togli("\"(turno T-[A-Z0-9-]+(?: versione [0-9]+)?: togli: [^\"]+)\"");
            if (std::regex_search(e.rifiuto, togli) && n(4)) {
                for (std::sregex_iterator i(e.rifiuto.begin(), e.rifiuto.end(), togli), fine; i != fine; ++i) righe.push_back((*i)[1]);
                ++riusciti["tolto quello che restava"];
                e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
                continue;
            }
            static const std::regex non_la_fa("\"(turno (T-[A-Z0-9-]+)(?: versione [0-9]+)?: non la fa)\"");
            if (contiene(e.rifiuto, "turni: come proposto") && !contiene(e.rifiuto, "Nessuna proposta") && proposta) {
                righe.push_back("turni: come proposto");
                e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
                if (std::getenv("KZERO_VEDI")) std::cout << "PROPOSTA " << righe.front() << "\n";
                EXPECT_TRUE(e.riuscito || contiene(e.rifiuto, "il mezzo era al posto giusto e adesso no")) << comando << ": la proposta non arriva in fondo\n" << e.rifiuto << storia_;
                ++riusciti["con la proposta"];
                continue;
            }
            static const std::regex senza_cambio("\"turno (T-[A-Z0-9-]+)(?: versione [0-9]+)?: pezzo: da LUOGO / a LUOGO\"");   // il punto di cambio non c'e' piu': qui nessuno dei due la fa
            bool intera = contiene(e.rifiuto, "pezzo: intera") && n(4);   // la fa tutta uno dei due, a caso: il suo turno finisce, o comincia, da un'altra parte
            std::vector<std::string> divisi;
            for (std::sregex_iterator i(e.rifiuto.begin(), e.rifiuto.end(), senza_cambio), fine; i != fine; ++i) divisi.push_back((*i)[1]);
            const std::size_t uno = divisi.empty() ? 0 : static_cast<std::size_t>(n(static_cast<int>(divisi.size())));
            for (std::size_t i = 0; i < divisi.size(); ++i)
                if (intera && i == uno) righe.push_back("turno " + divisi[i] + ": pezzo: intera");
                else if (non_la_fanno.insert(divisi[i]).second) righe.push_back("turno " + divisi[i] + ": non la fa");
            if (intera) {
                ++riusciti["tutta a uno"];
                e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
                continue;
            }
            for (std::sregex_iterator i(e.rifiuto.begin(), e.rifiuto.end(), non_la_fa), fine; i != fine; ++i)
                if (std::find(righe.begin(), righe.end(), (*i)[1].str()) == righe.end()) {
                    righe.push_back((*i)[1]);
                    non_la_fanno.insert((*i)[2]);
                }
            if (std::getenv("KZERO_VEDI")) std::cout << "RIFIUTO " << e.rifiuto << "\n";
            if (righe == erano) break;   // non c'e' una riga pronta (es. un altro luogo): il rifiuto dice la strada, e non si scrive niente
            e = lancia(comando, [&] { return passo(m_, comando, f, righe, kOggi); });
            if (e.riuscito) ++riusciti["con non la fa"];
            else if (giro == 7) ADD_FAILURE() << comando << ": le righe non arrivano in fondo\n" << e.rifiuto << storia_;
        }
        if (!e.riuscito) return false;
        EXPECT_LE(errori_nei_dati(lettura(m_)), errori) << comando << storia_ << "\n" << problemi(controlla(m_));
        const Foto dopo = foto(m_);
        const Lettura l = lettura(m_);
        const Index idx(l.pacchetto);
        std::map<Code, LineDays> regole;
        for (const LineTrip& x : l.pacchetto.line_register.trips) regole.emplace(x.code, LineDays(x, idx));
        for (const auto& [quale, turni] : prima.chi) {
            const auto r = regole.find(quale.first);
            if (r == regole.end() || !r->second.on(quale.second).would_run()) continue;
            for (const Code& x : turni) {
                if (non_la_fanno.count(x) || !dopo.ci_sono.count({x, quale.second})) continue;
                // D3: il turno che aveva solo la deviazione non riprende la corsa di sempre quando l'ha gia' un altro, e non la prendono in due.
                if (x.rfind("T-CASO-", 0) == 0 && dopo.chi.count(quale) && dopo.chi.at(quale).count("T-SOLO")) {
                    EXPECT_FALSE(dopo.chi.at(quale).count(x)) << comando << ": in due il " << text_from_day(quale.second) << storia_;
                    continue;
                }
                EXPECT_TRUE(dopo.chi.count(quale) && dopo.chi.at(quale).count(x)) << comando << ": " << x << " il " << text_from_day(quale.second) << " non fa piu' " << quale.first << storia_;
            }
        }
        return true;
    }

    // Un contenuto un po' diverso: la partenza o l'arrivo spostati di qualche minuto, o una fermata di meno.
    Righe contenuto(const LineTripBody& b) {
        const int come = n(5), di = std::vector<int>{-25, -12, -7, -4, 3, 6}[static_cast<std::size_t>(n(6))];
        const LineStop &prima = b.stops.front(), &ultima = b.stops.back();
        if (come == 4 && b.stops.size() > 2) return {"togli fermata: " + b.stops[1].place};
        const LineStop& s = come < 3 ? prima : ultima;
        return {"orario: " + s.place + " " + text_from_minutes(s.time + di)};
    }
    void uno(int k) {
        const Lettura l = lettura(m_);
        const std::vector<LineTrip>& tutte = l.pacchetto.line_register.trips;
        int quale = k < 3 ? 0 : n(13);
        // La corsa: per correggere, togliere o ridare dei giorni, una che li ha.
        std::vector<const LineTrip*> con_;
        for (const LineTrip& x : tutte)
            if ((quale <= 2 || quale == 5 || quale == 7 || quale >= 9) || (quale <= 4 && !x.deviations.empty()) || (quale == 6 && x.versions.size() > 1) || (quale == 8 && !x.interruptions.empty())) con_.push_back(&x);
        if (con_.empty()) {
            for (const LineTrip& x : tutte) con_.push_back(&x);
            quale = n(2) ? 5 : 7;
        }
        if (quale >= 11)   // la corsa divisa tra due turni perde il punto di cambio
            for (const LineTrip& x : tutte)
                if (x.code == "CL-000004" && line_versions_by_date(x).back()->stops.size() > 2) con_ = {&x};
        const LineTrip& t = *con_[static_cast<std::size_t>(n(static_cast<int>(con_.size())))];
        const Code c = t.code;
        const LineTripVersion& ultima = *line_versions_by_date(t).back();
        if (quale <= 2) {
            const std::string dal = data(0, 30), al = text_from_day(*day_from_text(dal) + 1 + n(12));
            segue("nuova-deviazione", di_linea(c, dal.c_str(), al.c_str()), con({"motivo: Lavori"}, contenuto(ultima)));
        } else if (quale <= 4 && !t.deviations.empty()) {
            const LineDeviation& d = t.deviations[static_cast<std::size_t>(n(static_cast<int>(t.deviations.size())))];
            const int come = n(4);
            const Cambia con_righe = [&](auto& p) {
                di_linea(c, "", "", d.number)(p);
                p.righe_dei_turni = true;
            };
            if (come == 0 && c == "CL-000001" && n(3)) segue("togli-deviazione", con_righe, {n(2) ? "turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53" : "turno T-PROVA: orario: PRESA 05:40 / 05:30-05:45"});
            else if (come == 0) segue("togli-deviazione", di_linea(c, "", "", d.number), {});
            else if (come == 1) segue("chiudi-deviazione", di_linea(c, "", d.to ? "" : text_from_day(d.from + 2 + n(8)).c_str(), d.number, 0, d.to.has_value()), {});
            else segue("correggi-deviazione", di_linea(c, "", "", d.number), come == 2 ? Righe{"al: " + text_from_day(d.from + n(20))} : contenuto(d));
        } else if (quale == 5) {
            const std::string dal = data(14, 20);
            segue("cambia-corsa-linea", di_linea(c, dal.c_str()), contenuto(ultima));
        } else if (quale >= 11 && c == "CL-000004" && ultima.stops.size() > 2) {
            const std::string dal = data(0, 30), al = text_from_day(*day_from_text(dal) + 1 + n(12));
            const Righe senza = {"togli fermata: " + ultima.stops[1].place};
            if (n(3)) segue("nuova-deviazione", di_linea(c, dal.c_str(), n(4) ? al.c_str() : ""), con({"motivo: Lavori"}, senza));
            else segue("cambia-corsa-linea", di_linea(c, dal.c_str()), senza);
        } else if (quale == 6 && ultima.number > 1) {
            if (n(2)) segue("togli-corsa-linea", di_linea(c, "", "", 0, ultima.number), {});
            else segue("correggi-corsa-linea", di_linea(c, "", "", 0, ultima.number), contenuto(ultima));
        } else if (quale == 7) {
            const std::string dal = data(0, 30), al = text_from_day(*day_from_text(dal) + n(5));
            lancia("interrompi-corse", [&] { return passo(m_, "interrompi-corse", corse(c, dal.c_str(), al.c_str(), "committente"), confermata({}), kOggi); });
        } else if (quale == 8 && !t.interruptions.empty()) {
            const Foto prima = foto(m_);
            const std::string dal = text_from_day(t.interruptions.front().from);
            const bool tornata = lancia("togli-interruzione", [&] { return passo(m_, "togli-interruzione", corse(c, dal.c_str()), {}, kOggi); }).riuscito;
            if (tornata) {
                EXPECT_EQ(foto(m_).chi, prima.chi) << storia_;
            }
        } else if (quale == 9) {
            const std::string dal = data(0, 30), al = text_from_day(*day_from_text(dal) + n(6));
            lancia("cambia-turno", [&] { return passo_turno(m_, "cambia-turno", riga("--turno T-PROVA --dal " + dal + " --al " + al), {"aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 08:10-08:20"}, kOggi); });
        } else if (quale == 10 && c == "CL-000003" && t.deviations.empty()) {   // la deviazione a un altro turno
            const std::string dal = data(0, 20), al = text_from_day(*day_from_text(dal) + 3 + n(8));
            if (!lancia("nuova-deviazione", [&] { return passo(m_, "nuova-deviazione", di_linea(c, dal.c_str(), al.c_str()), {"motivo: Lavori", "orario: F-PRADELLO 09:30", "turno T-SOLO: non la fa"}, kOggi); }).riuscito) return;
            const Code sua = lettura(m_).pacchetto.line_register.trip(c)->deviations.back().trip, nome = "T-CASO-" + std::to_string(++turni_);
            if (lancia("nuovo-turno", [&] {
                    return passo_turno(m_, "nuovo-turno", riga("--turno " + nome + " --azienda ALFA --ruolo autista --dal " + dal + " --al " + al),
                                       {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: " + sua}, kOggi);
                }).riuscito)
                ++riusciti["la deviazione a un altro turno"];
        }
    }
    void togli_tutto() {
        for (int giro = 0; giro < 60; ++giro) {
            const Lettura l = lettura(m_);
            bool uno = false;
            std::string perche;
            const auto prova = [&](const std::string& comando, const std::function<Passo()>& f) {
                if (uno) return;
                const Esito e = lancia(comando, f);
                uno = e.riuscito;
                if (!uno) perche += "\n" + comando + ": " + e.rifiuto;
            };
            bool resta = false;
            for (const Shift& s : l.pacchetto.shifts) {
                if (s.code.rfind("T-CASO-", 0) == 0) resta = true, prova("togli-turno", [&] { return passo_turno(m_, "togli-turno", riga("--turno " + s.code), {}, kOggi); });
                else
                    for (auto v = s.versions.rbegin(); v != s.versions.rend(); ++v)
                        if (v->number > 1) resta = true, prova("togli-turno", [&] { return passo_turno(m_, "togli-turno", riga("--turno " + s.code + " --versione " + std::to_string(v->number)), {}, kOggi); });
            }
            for (const LineTrip& t : l.pacchetto.line_register.trips) {
                for (const LineInterruption& i : t.interruptions) {
                    const std::string dal = text_from_day(i.from);
                    resta = true, prova("togli-interruzione", [&] { return passo(m_, "togli-interruzione", corse(t.code, dal.c_str()), {}, kOggi); });
                }
                for (auto d = t.deviations.rbegin(); d != t.deviations.rend(); ++d) resta = true, prova("togli-deviazione", [&] { return passo(m_, "togli-deviazione", di_linea(t.code, "", "", d->number), {}, kOggi); });
                // Dall'ultima scritta: una versione rida' la fine a quella che ha accorciato.
                int ultima = 1;
                for (const LineTripVersion& v : t.versions) ultima = std::max(ultima, v.number);
                if (ultima > 1) resta = true, prova("togli-corsa-linea", [&] { return passo(m_, "togli-corsa-linea", di_linea(t.code, "", "", 0, ultima), {}, kOggi); });
            }
            if (!resta) return;
            ASSERT_TRUE(uno) << "non si toglie:" << perche << storia_;
        }
        FAIL() << "non finisce" << storia_;
    }

    std::mt19937 caso_;
    PacchettoInMemoria m_, inizio_;
    std::string storia_ = "\nFin qui:";
    int turni_ = 0;
    bool base_cambiata_ = false;
};

}  // namespace

class SeguonoACaso : public ::testing::TestWithParam<int> {};
TEST_P(SeguonoACaso, ChiLaFacevaLaFa) {
    ACaso c(static_cast<std::uint32_t>(4900 + GetParam()));
    c.vai(18);
    if (std::getenv("KZERO_VEDI"))
        for (const auto& [k, q] : c.riusciti) std::cout << GetParam() << " " << k << " " << q << "\n";
    EXPECT_GT(c.riusciti["nuova-deviazione"] + c.riusciti["cambia-corsa-linea"], 0);
}
INSTANTIATE_TEST_SUITE_P(Semi, SeguonoACaso, ::testing::Range(0, std::getenv("KZERO_SEMI") ? std::atoi(std::getenv("KZERO_SEMI")) : 8));
