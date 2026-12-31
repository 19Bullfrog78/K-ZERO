// K-Zero API - i preavvisi (K-048, punto 3): kzero nuovo-preavviso, correggi-preavviso, togli-preavviso (scrivono preavvisi.json) e kzero preavvisi (l'elenco, legge soltanto).
// Una corsa che potrebbe non farsi: non cambia ne' corse, ne' orari, ne' km, ne' ore, ne' controlli; si vede accanto alla corsa e in testa al turno, con "presentarsi comunque". Come
// gli altri comandi a mano: pacchetto chiuso, i due permessi, anteprima senza --scrivi, valori dopo la password, la voce nel registro degli accessi.
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#define KZERO_ISATTY 1
#endif

#include "accesso.hpp"
#include "campi_ingresso.hpp"
#include "chiusura.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "giorni.hpp"
#include "preavvisi_testi.hpp"
#include "righe_campi.hpp"
#include "ristampa.hpp"
#include "schede_scrittura.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
using kzero::Code;
using kzero::Day;
using kzero::TripNotice;

enum class Azione { Nuovo, Corretto, Tolto };
constexpr std::size_t kCorseNelTesto = 20;

std::string data(Day d) { return kzero::text_from_day(d); }
Day oggi(const Parametri& p) { return p.data_sblocco ? *p.data_sblocco : 0; }   // --data: scritta dall'utente (il programma non usa l'orologio)
[[noreturn]] void non_ammesso(const std::string& m) { throw ErroreKZero(Errore::PreavvisoNonAmmesso, "Preavviso non scritto: " + m + ". Niente e' cambiato."); }
std::string elenco_di(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
std::string periodo(kzero::DateRange r) { return r.from == r.to ? "il " + data(r.from) : "dal " + data(r.from) + " al " + data(r.to); }

std::vector<Code> codici(const std::string& t, const char* parametro, const char* esempio) {
    std::vector<Code> v;
    for (const std::string& c : kzero::righe::dividi(t, ';')) {
        if (c.empty()) continue;
        if (!kzero::righe::codice_ok(c)) throw ErroreKZero(Errore::ValoreScrittoMale, std::string(parametro) + " e' un elenco di codici separati da \";\" (es. \"" + esempio + "\").");
        if (std::find(v.begin(), v.end(), c) == v.end()) v.push_back(c);
    }
    if (v.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, std::string("Serve almeno un codice in ") + parametro + ".");
    return v;
}
std::vector<int> numeri(const std::string& t, bool uno) {
    std::vector<int> v;
    for (const std::string& c : kzero::righe::dividi(t, ';')) {
        if (c.empty()) continue;
        const std::optional<int> n = kzero::righe::intero(c, 1000000);
        if (!n || *n < 1) throw ErroreKZero(Errore::ValoreScrittoMale, uno ? "--numero e' il numero del preavviso (es. 3)." : "--numeri e' un elenco di numeri separati da \";\" (es. \"3;5\").");
        if (std::find(v.begin(), v.end(), *n) == v.end()) v.push_back(*n);
    }
    if (v.empty() || (uno && v.size() != 1)) throw ErroreKZero(Errore::ParametroObbligatorio, uno ? "Serve un numero solo in --numero." : "Serve almeno un numero in --numeri.");
    return v;
}

// --- Il calcolo --------------------------------------------------------------------------------------------------------------------------------------------------------

struct CorsaPresa {   // valori, non puntatori: il pacchetto di prima puo' non esserci piu' quando si scrive l'uscita
    Code corsa;
    std::string nome;
    kzero::Minutes ora = 0;
    std::set<Day> giorni, tutti;   // quelli in cui gira dentro il preavviso; quelli in cui gira, da un capo all'altro
};
struct Calcolo {
    Lettura nuova;
    Azione azione = Azione::Nuovo;
    std::vector<TripNotice> toccati;    // com'e' adesso; tolto: com'era
    std::vector<std::string> cosa;
    std::vector<std::vector<CorsaPresa>> prende;
    ristampa::Esito ristampa;
    std::string titolo, nota;
};

std::string scelta(const TripNotice& n) {
    const auto v = [](const std::vector<kzero::Ref>& r) {
        std::vector<std::string> x;
        for (const kzero::Ref& c : r) x.push_back(c.code);
        return elenco_di(x);
    };
    if (!n.trips.empty()) return (n.trips.size() == 1 ? "corsa " : "corse ") + v(n.trips);
    if (!n.lines.empty()) return (n.lines.size() == 1 ? "linea " : "linee ") + v(n.lines);
    return n.lot ? "lotto " + n.lot->code : "tutte le corse dell'azienda " + n.company->code;
}
// Quali corse prende e in quali giorni: quelli in cui girano, o girerebbero se non fossero annullate.
std::vector<CorsaPresa> prende(const kzero::TripNotices& regola, const kzero::Planner& piano, const TripNotice& n) {
    std::vector<CorsaPresa> v;
    const kzero::DateRange p = piano.days().period();
    for (const kzero::Trip* t : regola.trips_of(n)) {
        CorsaPresa c;
        c.corsa = t->code;
        c.nome = t->name;
        c.ora = t->passages.front().time;
        for (Day d = std::max(p.from, n.valid.from); d <= std::min(p.to, n.valid.to); ++d)
            if (piano.days().active(t->calendar.code, d) || piano.cancelled().on(t->code, d)) c.giorni.insert(d);
        c.tutti = c.giorni;
        if (!c.giorni.empty()) v.push_back(std::move(c));
    }
    std::stable_sort(v.begin(), v.end(), [](const CorsaPresa& a, const CorsaPresa& b) {
        return std::tie(a.ora, a.corsa) < std::tie(b.ora, b.corsa);
    });
    return v;
}

void scelta_da(const Parametri& par, const Lettura& l, TripNotice& n) {
    const kzero::Package& p = l.pacchetto;
    const kzero::Index idx(p);
    const auto ref = [](const Code& c) { return kzero::Ref{c, {}}; };
    if ((par.corse.empty() ? 0 : 1) + (par.linee.empty() ? 0 : 1) + (par.lotto.empty() ? 0 : 1) + (par.azienda.empty() ? 0 : 1) != 1)
        throw ErroreKZero(Errore::ParametroObbligatorio, "Serve uno solo tra --corse (una o piu', separate da \";\"), --linee, --lotto e --azienda.");
    if (!par.corse.empty()) {
        std::vector<std::string> sbagliate;
        for (const Code& c : codici(par.corse, "--corse", "CL-000001;CL-000002")) {
            const bool scheda = std::any_of(p.service_cards.begin(), p.service_cards.end(), [&](const kzero::ServiceCard& s) { return s.code == c; });
            if (!p.line_register.trip(c) && !scheda) {
                const Code chi = kzero::trip_owner(p, c);
                if (!chi.empty())
                    sbagliate.push_back(c + " e' fatta da" + (p.line_register.trip(chi) ? "lla corsa di linea " : "lla scheda ") + chi + ", e il suo codice cambia a ogni versione: usare --corse " + chi);
                else if (!idx.trip(c)) sbagliate.push_back("la corsa " + c + " non c'e' (si scrive il codice della corsa di linea, della scheda, o della corsa)");
            }
            n.trips.push_back(ref(c));
        }
        if (!sbagliate.empty()) non_ammesso(elenco_di(sbagliate, "; "));
    } else if (!par.linee.empty()) {
        for (const Code& c : codici(par.linee, "--linee", "LN-000001;LN-000002")) {
            if (!p.line_register.line(c)) non_ammesso("la linea " + c + " non c'e' nel registro (kzero linee le elenca)");
            n.lines.push_back(ref(c));
        }
    } else if (!par.lotto.empty()) {
        if (!idx.lot(par.lotto) && !p.line_register.lot(par.lotto)) non_ammesso("il lotto " + par.lotto + " non c'e'");
        n.lot = ref(par.lotto);
    } else {
        if (!idx.company(par.azienda)) non_ammesso("l'azienda " + par.azienda + " non c'e' (pacchetto.json)");
        n.company = ref(par.azienda);
    }
}

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe) {
    if (!vecchia.forma_valida()) throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    Calcolo c;
    c.azione = azione;
    kzero::NoticeRegister r = vecchia.pacchetto.notices;
    r.present = true;
    const kzero::LineMark segno{kzero::ManualMark{par.riferimento, oggi(par)}, par.utente};
    if (azione == Azione::Tolto) {
        const std::vector<int> quali = numeri(par.numeri, false);
        std::vector<std::string> mancano, detti;
        for (int n : quali) {
            const auto i = std::find_if(r.notices.begin(), r.notices.end(), [&](const TripNotice& x) { return x.number == n; });
            if (i == r.notices.end()) {
                mancano.push_back(std::to_string(n));
                continue;
            }
            c.toccati.push_back(*i);
            r.notices.erase(i);
            r.removed.push_back({n, segno});
            detti.push_back(std::to_string(n));
        }
        if (!mancano.empty())
            throw ErroreKZero(Errore::PreavvisoNonTrovato, (mancano.size() == 1 ? "Il preavviso " : "I preavvisi ") + elenco_di(mancano) + (mancano.size() == 1 ? " non c'e'" : " non ci sono") +
                                                               " (kzero preavvisi li elenca). Niente e' cambiato.");
        c.titolo = (detti.size() == 1 ? "Preavviso tolto: " : "Preavvisi tolti: ") + elenco_di(detti) + ". Le corse si fanno come prima.";
        c.nota = "preavvisi tolti: " + elenco_di(detti);
    } else {
        const preavvisi::Valori v = preavvisi::leggi(righe, azione == Azione::Corretto);
        TripNotice n;
        if (azione == Azione::Nuovo) {
            scelta_da(par, vecchia, n);
            n.number = r.last + 1;
            n.valid = {*par.dal, *par.al};
            if (!v.motivo) non_ammesso("serve anche \"motivo: ...\" (perche' la corsa potrebbe non farsi, es. neve; senza nomi di persone e senza motivi di salute)");
            n.reason = *v.motivo;
            n.mark = segno;
        } else {
            const int quale = numeri(par.numeri, true).front();
            const auto i = std::find_if(r.notices.begin(), r.notices.end(), [&](const TripNotice& x) { return x.number == quale; });
            if (i == r.notices.end())
                throw ErroreKZero(Errore::PreavvisoNonTrovato, "Il preavviso " + std::to_string(quale) + " non c'e' (kzero preavvisi li elenca). Niente e' cambiato.");
            n = *i;
            if (v.dal && *v.dal != n.valid.from) c.cosa.push_back("dal");
            if (v.al && *v.al != n.valid.to) c.cosa.push_back("al");
            if (v.motivo && *v.motivo != n.reason) c.cosa.push_back("motivo");
            if (c.cosa.empty()) non_ammesso("nessun valore cambia (sull'ingresso: \"dal: ...\", \"al: ...\", \"motivo: ...\")");
            n.valid = {v.dal.value_or(n.valid.from), v.al.value_or(n.valid.to)};
            n.reason = v.motivo.value_or(n.reason);
            n.edits.push_back({segno, c.cosa, {}});
        }
        if (n.valid.to < n.valid.from) non_ammesso("finirebbe il " + data(n.valid.to) + ", prima di cominciare (" + data(n.valid.from) + ")");
        if (azione == Azione::Nuovo) {
            r.last = n.number;
            r.notices.push_back(n);
        } else {
            *std::find_if(r.notices.begin(), r.notices.end(), [&](const TripNotice& x) { return x.number == n.number; }) = n;
        }
        c.toccati.push_back(n);
        c.titolo = "Preavviso " + std::to_string(n.number) + (azione == Azione::Nuovo ? " scritto" : " corretto") + ", " + periodo(n.valid) + ", " + scelta(n) + ". Motivo: " + n.reason + ".";
        c.nota = std::string("preavviso ") + (azione == Azione::Nuovo ? "nuovo: " : "corretto: ") + std::to_string(n.number);
    }
    c.nuova = schede::con_documenti(vecchia, {{preavvisi::kFile, preavvisi::documento(r)}});
    const Lettura& dove = azione == Azione::Tolto ? vecchia : c.nuova;
    const kzero::Planner piano(dove.pacchetto);
    const kzero::TripNotices regola(dove.pacchetto, piano.index());
    for (const TripNotice& n : c.toccati) {
        c.prende.push_back(prende(regola, piano, n));
        if (azione != Azione::Tolto && c.prende.back().empty())
            non_ammesso(periodo(n.valid) + " non gira nessuna di queste corse (" + scelta(n) + "), dentro il periodo del pacchetto");
    }
    c.ristampa = ristampa::cosa_cambia(vecchia, c.nuova, oggi(par));
    return c;
}

// --- L'uscita ----------------------------------------------------------------------------------------------------------------------------------------------------------

Json scelta_json(const TripNotice& n) {
    const auto v = [](const std::vector<kzero::Ref>& r) -> Json {
        Json x = Json::array();
        for (const kzero::Ref& c : r) x.push_back(c.code);
        return x.empty() ? Json(nullptr) : x;
    };
    return {{"numero", n.number}, {"corse", v(n.trips)}, {"linee", v(n.lines)}, {"lotto", n.lot ? Json(n.lot->code) : Json(nullptr)}, {"azienda", n.company ? Json(n.company->code) : Json(nullptr)},
            {"dal", data(n.valid.from)}, {"al", data(n.valid.to)}, {"motivo", n.reason}};
}
Json prende_json(const std::vector<CorsaPresa>& v) {
    Json j = Json::array();
    for (const CorsaPresa& c : v)
        j.push_back({{"corsa", c.corsa}, {"ora", kzero::text_from_minutes(c.ora)}, {"nome", c.nome.empty() ? Json(nullptr) : Json(c.nome)},
                     {"giornate", giorni::json(c.giorni, c.tutti)}});
    return j;
}
std::string prende_testo(const std::vector<CorsaPresa>& v, const char* rientro) {
    std::string t;
    for (std::size_t k = 0; k < v.size() && k < kCorseNelTesto; ++k)
        t += std::string(rientro) + "- " + v[k].corsa + " delle " + kzero::text_from_minutes(v[k].ora) + (v[k].nome.empty() ? "" : " (" + v[k].nome + ")") + ": " +
             giorni::testo(v[k].giorni, v[k].tutti, 5) + "\n";
    if (v.size() > kCorseNelTesto) t += std::string(rientro) + "- e altre " + std::to_string(v.size() - kCorseNelTesto) + " (tutte con --formato json)\n";
    return t;
}

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Visibilita vista = accesso::classi_chieste(par);
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = c.azione == Azione::Nuovo ? "nuovo" : c.azione == Azione::Corretto ? "corretto" : "tolto";
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento;
        j["data"] = data(oggi(par));
        Json v = Json::array();
        for (std::size_t k = 0; k < c.toccati.size(); ++k) {
            v.push_back(scelta_json(c.toccati[k]));
            v.back()["prende"] = prende_json(c.prende[k]);
        }
        j["preavvisi"] = v;
        j["cosa_cambia"] = c.cosa;
        ristampa::nel_json(j, c.ristampa, vista);
        Json av = Json::array();
        for (const accesso::AvvisoMostrato& a : avvisi) av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
        j["avvisi"] = av;
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    t += c.titolo + "\n";
    if (!c.cosa.empty()) t += "Cosa cambia: " + elenco_di(c.cosa) + ".\n";
    for (std::size_t k = 0; k < c.toccati.size(); ++k) {
        t += c.azione == Azione::Tolto ? "Il preavviso " + std::to_string(c.toccati[k].number) + " (" + periodo(c.toccati[k].valid) + ", " + c.toccati[k].reason + ") prendeva "
                                       : std::string("Prende ");
        t += std::to_string(c.prende[k].size()) + (c.prende[k].size() == 1 ? " corsa:\n" : " corse:\n") + prende_testo(c.prende[k], "  ");
    }
    if (c.azione != Azione::Tolto) t += "Non cambia niente nei turni: chi fa queste corse si presenta comunque. Se si annullano davvero: kzero interrompi-corse (solo le linee), con la conferma.\n";
    t += ristampa::in_fondo(c.ristampa, vista);
    t += "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) + (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return {t, 0};
}

Azione azione_di(const DefinizioneComando& c) { return c.nome == "nuovo-preavviso" ? Azione::Nuovo : c.nome == "correggi-preavviso" ? Azione::Corretto : Azione::Tolto; }

std::vector<std::string> righe_dall_ingresso(bool nuovo) {
    std::function<int()> byte = accesso::ambiente().valori;
    if (!byte) {
#if defined(KZERO_ISATTY)
        if (::isatty(0))
            std::fputs(nuovo ? "Scrivi il motivo (es. \"motivo: Neve\"); una riga vuota per finire.\n"
                             : "Scrivi i valori, una riga per valore (es. \"al: 2027-02-05\", \"motivo: Neve\"); una riga vuota per finire.\n", stderr);
#else
        (void)nuovo;
#endif
        byte = campi::ingresso_standard();
    }
    const campi::Righe r = campi::leggi(byte);
    if (r.motivo != campi::Motivo::Nessuno)
        throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(r.riga) + ": " + campi::spiegazione(r.motivo) + ". Niente e' cambiato.");
    return r.righe;
}

}  // namespace

Risultato esegui_preavviso(const DefinizioneComando& comando, const Parametri& par) {
    const Azione azione = azione_di(comando);
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    std::vector<std::string> righe;   // i valori dopo la password, prima di aprire la cassaforte
    if (azione != Azione::Tolto) righe = righe_dall_ingresso(azione == Azione::Nuovo);
    const Visibilita mostrate = accesso::classi_chieste(par);
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome, mostrate, "anteprima dei preavvisi", accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Calcolo c = calcola(azione, leggi_pacchetto(CartellaSuDisco(cartella), &v), par, righe);
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita(comando, par, c, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Calcolo> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola(azione, vecchia, par, righe);
        return std::make_pair(calcolo->nuova, calcolo->nota);
    }, mostrate);
    return uscita(comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

PreavvisoSu preavviso_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe) {
    const Calcolo c = calcola(azione_di(comando), vecchia, par, righe);
    return {c.nuova, uscita(comando, par, c, true, cassaforte::Riepilogo(), 0, {})};
}

// --- L'elenco (kzero preavvisi) ----------------------------------------------------------------------------------------------------------------------------------------

Risultato esegui_preavvisi(const DefinizioneComando& comando, const Parametri& par) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando.nome, "elenco dei preavvisi");
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " + par.argomenti.at(0) + ").");
    return preavvisi_su(comando, par, std::move(lc));
}

Risultato preavvisi_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const kzero::Planner piano(p);
    const kzero::TripNotices regola(p, piano.index());
    std::vector<const TripNotice*> v;
    for (const TripNotice& n : p.notices.notices)
        if (!par.data || (*par.data >= n.valid.from && *par.data <= n.valid.to)) v.push_back(&n);
    std::stable_sort(v.begin(), v.end(), [](const TripNotice* a, const TripNotice* b) { return a->number < b->number; });
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["data"] = par.data ? Json(data(*par.data)) : Json(nullptr);
        Json e = Json::array();
        for (const TripNotice* n : v) {
            Json x = scelta_json(*n);
            x["prende"] = prende_json(prende(regola, piano, *n));
            x["scritta"] = {{"data", data(n->mark.mark.date)}, {"riferimento", n->mark.mark.reference}, {"utente", n->mark.user}};
            x["correzioni"] = n->edits.size();
            e.push_back(x);
        }
        j["preavvisi"] = e;
        return {testo_json(j), 0};
    }
    if (v.empty()) return {par.data ? "Nessun preavviso il " + data(*par.data) + ".\n" : std::string("Nessun preavviso.\n"), 0};
    std::string t = "Corse che potrebbero non farsi (chi le fa si presenta comunque):\n";
    for (const TripNotice* n : v) {
        const std::vector<CorsaPresa> c = prende(regola, piano, *n);
        t += "Preavviso " + std::to_string(n->number) + ", " + periodo(n->valid) + ", " + scelta(*n) + ". Motivo: " + n->reason + ". Scritto il " + data(n->mark.mark.date) + " (" + n->mark.mark.reference + ").\n";
        t += c.empty() ? "  In quei giorni non gira nessuna di queste corse, dentro il periodo del pacchetto.\n" : prende_testo(c, "  ");
    }
    return {t, 0};
}

}  // namespace kzero::api
