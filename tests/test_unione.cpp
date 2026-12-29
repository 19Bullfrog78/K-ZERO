// K-Zero - prove interne della separazione e dell'unione dei dati con la cassaforte (K-010), senza cifratura: il pacchetto
// demo separato in memoria in file normali e valori, poi riletto da utenti con permessi diversi.
// - la separazione segue la stessa regola delle classi con cui kzero controlla conta i valori;
// - l'unione e' per codice (o per la chiave dichiarata nello schema), mai per posizione: un riordino non cambia nulla, un
//   elemento tolto o cambiato e' un errore K-CTR-094, mai un valore sull'elemento sbagliato;
// - per chi non ha un permesso i campi di quella classe valgono come presenti ma non leggibili.
#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "chiusura.hpp"
#include "classi.hpp"
#include "comandi.hpp"
#include "controllo.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "formato_dati.hpp"
#include "controlli.hpp"
#include "lettore.hpp"
#include "riservatezza.hpp"
#include "punti_prove.hpp"
#include "schede_prove.hpp"
#include "orari.hpp"
#include "schemi_dati.hpp"
#include "tempo.hpp"
#include "turni.hpp"
#include "vista.hpp"
#include "ditta_prove.hpp"
#include "persone_prove.hpp"
#include "finestre_prove.hpp"
#include "legami_prove.hpp"
#include "finestre_scheda_prove.hpp"
#include "turni_scrittura.hpp"

using namespace kzero::api;
using kzero::Check;

namespace {

// Un pacchetto in memoria (file -> testo).
class InMemoria : public Sorgente {
public:
    std::vector<Sorgente::Voce> voci() const override {
        std::vector<Sorgente::Voce> v;
        for (const auto& [nome, testo] : file) v.push_back({nome, false});
        return v;
    }
    FileLetto leggi(const std::string& nome, std::uintmax_t massimo) const override {
        FileLetto out;
        const auto it = file.find(nome);
        if (it == file.end()) return out;
        if (it->second.size() > massimo) {
            out.esito = FileLetto::Esito::TroppoGrande;
            return out;
        }
        out.esito = FileLetto::Esito::Letto;
        out.testo = it->second;
        return out;
    }
    std::map<std::string, std::string> file;
};

InMemoria demo_in_chiaro() {
    InMemoria m;
    const PacchettoIncorporato demo("esempi/demo");
    for (const auto& v : demo.voci()) m.file[v.nome] = demo.leggi(v.nome, kMassimoByteFile).testo;
    return m;
}

const std::string kId = "00112233445566778899aabbccddeeff";

// Il pacchetto chiuso in memoria: i file normali (con il manifesto che dichiara la cassaforte e un file della cassaforte
// finto: il lettore guarda solo che ci sia) e i valori, come li darebbe la cassaforte aperta.
struct Chiuso {
    InMemoria normali;
    std::vector<Voce> voci;
};

Chiuso chiudi(const InMemoria& chiaro) {
    const Lettura l = leggi_pacchetto(chiaro);
    if (!l.forma_valida()) throw std::logic_error("pacchetto con errori di forma");
    chiusura::Separazione s = chiusura::separa(l);
    Chiuso c;
    for (auto& [file, doc] : s.normali) {
        const JsonDati d = file == "pacchetto.json" ? chiusura::manifesto_chiuso(doc, kId, 1) : doc;
        c.normali.file[file] = chiusura::testo_file(d);
    }
    c.normali.file["cassaforte.kzc"] = "finta";
    for (Voce& v : s.contenuto.personali) c.voci.push_back(std::move(v));
    for (Voce& v : s.contenuto.particolari) c.voci.push_back(std::move(v));
    for (Voce& v : s.contenuto.legati) c.voci.push_back(std::move(v));
    return c;
}

ValoriCassaforte valori(const Chiuso& c, Visibilita leggibili) {
    ValoriCassaforte v;
    v.leggibili = leggibili;
    v.id = kId;
    v.generazione = 1;
    // Come la cassaforte vera: i valori legati a un luogo sensibile solo a chi ha tutti e due i permessi.
    for (const Voce& x : c.voci) {
        const bool apre = x.legato                         ? leggibili.personali && leggibili.particolari
                          : x.classe == Classe::Particolare ? leggibili.particolari
                                                            : leggibili.personali;
        if (apre) v.voci.push_back(&x);
    }
    return v;
}

std::string elenco_problemi(const std::vector<kzero::Problem>& problemi) {
    std::string s;
    for (const auto& p : problemi)
    {
        s += definizione_controllo(p.check).codice + " " + p.where.file + " " + p.where.pointer;
        for (const auto& x : p.params) s += " [" + x.name + ": " + x.text + "]";
        s += "\n";
    }
    return s;
}

}  // namespace

// Separare e riunire il demo da' gli stessi dati; nei file normali non resta nessun valore personale o particolare.
TEST(Unione, DemoChiusoERiapertoUguale) {
    const InMemoria chiaro = demo_in_chiaro();
    const Lettura originale = leggi_pacchetto(chiaro);
    const Chiuso c = chiudi(chiaro);
    const ValoriCassaforte tutti = valori(c, {true, true});
    const Lettura riaperta = leggi_pacchetto(c.normali, &tutti);
    EXPECT_TRUE(riaperta.forma_valida()) << elenco_problemi(riaperta.problemi);
    std::string differenza;
    EXPECT_TRUE(chiusura::stessi_dati(originale, riaperta, differenza)) << differenza;
    EXPECT_EQ(riaperta.in_chiaro.personali + riaperta.in_chiaro.particolari, 0u);
}

// Esperimento: lettura per ogni tipo di utente (nessuna eccezione, nessun errore di forma).
TEST(Unione, LetturaConPermessiParziali) {
    const Chiuso c = chiudi(demo_in_chiaro());
    for (const Visibilita v : {Visibilita{true, false}, Visibilita{false, true}, Visibilita{false, false}}) {
        const ValoriCassaforte x = valori(c, v);
        const Lettura l = leggi_pacchetto(c.normali, &x);
        EXPECT_TRUE(l.forma_valida()) << v.personali << v.particolari << "\n" << elenco_problemi(l.problemi);
    }
}

// --- Controlli che dipendono da una classe di dati ------------------------------------------------------------------------

namespace {

// Le modifiche del demo usate dalle prove sul programma (tests/CMakeLists.txt, MODIFICA IMPOSTA e TOGLI): un corpo di
// pacchetti rotti in tanti modi diversi, gia' scelti per far scattare i controlli.
struct Modifica {
    std::string operazione, file, puntatore, valore;
};

std::vector<Modifica> modifiche_delle_prove() {
    std::ifstream f(KZERO_CARTELLA_PROVE "/CMakeLists.txt", std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string t = ss.str();
    std::vector<Modifica> out;
    const auto token = [&](std::size_t& i) {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\n' || t[i] == '\r')) ++i;
        std::string s;
        if (i < t.size() && t[i] == '"') {
            for (++i; i < t.size() && t[i] != '"'; ++i) {
                if (t[i] == '\\' && i + 1 < t.size()) ++i;
                s += t[i];
            }
            ++i;
            return s;
        }
        while (i < t.size() && t[i] != ' ' && t[i] != '\n' && t[i] != ')') s += t[i++];
        return s;
    };
    for (std::size_t i = t.find("MODIFICA "); i != std::string::npos; i = t.find("MODIFICA ", i + 1)) {
        std::size_t k = i + 9;
        Modifica m;
        m.operazione = token(k);
        if (m.operazione != "IMPOSTA" && m.operazione != "TOGLI") continue;
        m.file = token(k);
        m.puntatore = token(k);
        if (m.operazione == "IMPOSTA") m.valore = token(k);
        out.push_back(m);
    }
    return out;
}

std::optional<InMemoria> modificato(const InMemoria& base, const Modifica& m) {
    InMemoria x = base;
    const auto it = x.file.find(m.file);
    if (it == x.file.end()) return std::nullopt;
    JsonDati d = JsonDati::parse(it->second);
    try {
        const JsonDati::json_pointer p(m.puntatore);
        if (m.operazione == "TOGLI") {
            JsonDati& padre = d.at(p.parent_pointer());
            if (padre.is_array()) padre.erase(std::stoul(p.back()));
            else padre.erase(p.back());
        } else {
            JsonDati& padre = d.at(p.parent_pointer());
            const JsonDati valore = JsonDati::parse(m.valore);
            if (padre.is_array() && p.back() != "-" && std::stoul(p.back()) == padre.size()) padre.push_back(valore);
            else d[p] = valore;
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    it->second = d.dump(2);
    return x;
}

// Un problema come testo, per confrontare due letture (controllo, variante, posizione e valori).
std::string come_testo(const kzero::Problem& p) {
    std::string s = definizione_controllo(p.check).codice + "/" + std::to_string(p.variant) + " " + p.where.file + " " +
                    p.where.pointer;
    for (const auto& x : p.params) {
        s += " " + x.name + "=" + x.text + ":" + std::to_string(x.number);
        for (const kzero::Day d : x.days) s += "," + std::to_string(d);
    }
    return s;
}

std::vector<kzero::Problem> tutti_i_problemi(const Lettura& l) {
    std::vector<kzero::Problem> tutti = l.problemi;
    if (l.forma_valida()) {
        const auto contenuto = kzero::check_package(l.pacchetto);
        tutti.insert(tutti.end(), contenuto.begin(), contenuto.end());
    }
    return tutti;
}

// I problemi di una lettura, giorno per giorno (un testo per problema e giorno: un problema certo puo' coprire solo una parte dei
// giorni, K-017), divisi come li tratta il resoconto (controllo.cpp) per un utente che apre le classi "leggibili": mostrati;
// non verificati (K-017: dei controlli dei turni, per chi apre i personali ma non i particolari, se dipendono dal tipo di
// servizio: si contano soltanto); gli altri, che stanno in un dato (o rivelano un dato) che "leggibili" non apre, mancano.
struct ProblemiPerGiorno {
    std::set<std::string> mostrati;
    std::set<std::string> non_verificati;   // con la chiave larga (chiave_larga)
};

// Un problema in un giorno, con la chiave larga: il controllo, il turno, la persona o il mezzo e il giorno. Un problema non
// verificato puo' nominare un'altra causa (es. un altro servizio) di quello di chi ha tutti i permessi.
std::string chiave_larga(const std::string& codice, const kzero::Problem& p, const std::string& giorno) {
    std::string s = codice;
    for (const char* nome : {"turno", "persona", "mezzo"})
        for (const auto& x : p.params)
            if (x.name == nome) {
                s += " " + x.name + "=" + x.text;
                break;
            }
    return s + " " + giorno;
}

ProblemiPerGiorno problemi_per_giorno(const Lettura& l, const Visibilita& leggibili) {
    ProblemiPerGiorno out;
    for (const auto& p : tutti_i_problemi(l)) {
        const DefinizioneControllo& d = definizione_controllo(p.check);
        const bool non_verificato = d.turni && leggibili.personali && !leggibili.particolari && (p.unverified || p.by_service_kind);
        if (!non_verificato &&
            !verificabile(d, p, classe_della_posizione(p.where, l), in_trasportato(p.where, l), leggibili))
            continue;
        std::vector<kzero::Day> giorni;
        kzero::Problem senza = p;
        for (auto& x : senza.params)
            if (x.kind == kzero::Param::Kind::Days) {
                giorni = x.days;
                x.days.clear();
            }
        std::vector<std::string> per_giorno;
        if (giorni.empty()) per_giorno.push_back("");
        for (const kzero::Day g : giorni) per_giorno.push_back(kzero::text_from_day(g));
        for (const std::string& g : per_giorno) {
            if (non_verificato) out.non_verificati.insert(chiave_larga(d.codice, p, g));
            else out.mostrati.insert(come_testo(senza) + " giorno=" + g);
        }
    }
    return out;
}

}  // namespace

namespace {

// Modifiche mirate ai dati personali e particolari del demo (le modifiche delle prove sul programma toccano soprattutto i
// dati comuni): tipi dei servizi e dei gruppi, esigenze, assistente, carrozzine, competenze, ruoli, abilitazioni,
// autorizzazioni, disponibilita', preferenze, assenze, coordinate dei luoghi privati.
std::vector<Modifica> modifiche_dei_dati_riservati(const InMemoria& demo) {
    std::vector<Modifica> out;
    const auto imposta = [&](const std::string& file, const std::string& p, const std::string& v) {
        out.push_back({"IMPOSTA", file, p, v});
    };
    const JsonDati servizi = JsonDati::parse(demo.file.at("servizi.json"));
    for (std::size_t i = 0; i < servizi.at("servizi").size(); ++i) {
        const std::string ps = "/servizi/" + std::to_string(i);
        for (const char* t : {"\"linea\"", "\"scolastico\"", "\"disabili\""}) imposta("servizi.json", ps + "/tipo", t);
        imposta("servizi.json", ps + "/competenze_richieste", "[\"PEDANA\"]");
        imposta("servizi.json", ps + "/competenze_richieste", "[\"INFANZIA\"]");
        const JsonDati& gruppi = servizi.at("servizi")[i].at("domanda").at("gruppi");
        for (std::size_t k = 0; k < gruppi.size(); ++k) {
            const std::string pg = ps + "/domanda/gruppi/" + std::to_string(k);
            for (const char* t : {"\"studenti\"", "\"disabili\"", "\"utenti_linea\"", "\"adulti_autorizzati\""})
                imposta("servizi.json", pg + "/tipo", t);
            imposta("servizi.json", pg + "/assistente_richiesto", "true");
            imposta("servizi.json", pg + "/assistente_richiesto", "false");
            if (!gruppi[k].at("fermate").empty()) {
                imposta("servizi.json", pg + "/fermate/0/carrozzine", "2");
                imposta("servizi.json", pg + "/fermate/0/ausili_piegati", "3");
            }
            const JsonDati& pass = gruppi[k].contains("passeggeri") ? gruppi[k].at("passeggeri") : JsonDati::array();
            for (std::size_t q = 0; q < pass.size(); ++q) {
                const std::string pp = pg + "/passeggeri/" + std::to_string(q);
                imposta("servizi.json", pp + "/esigenze", "{\"carrozzina\": \"sulla_carrozzina\", \"assistente\": true}");
                imposta("servizi.json", pp + "/esigenze", "{\"ausili_piegati\": 2}");
            }
        }
    }
    const JsonDati turni = JsonDati::parse(demo.file.at("turni.json"));
    for (std::size_t i = 0; i < turni.at("turni").size(); ++i)
        imposta("turni.json", "/turni/" + std::to_string(i) + "/competenze_richieste", "[\"PEDANA\"]");
    const JsonDati persone = JsonDati::parse(demo.file.at("persone.json"));
    for (std::size_t i = 0; i < persone.at("persone").size(); ++i) {
        const std::string pp = "/persone/" + std::to_string(i);
        imposta("persone.json", pp + "/ruoli", "[\"autista\"]");
        imposta("persone.json", pp + "/ruoli", "[\"assistente\"]");
        imposta("persone.json", pp + "/abilitazioni", "[{\"tipo\": \"B\"}]");
        imposta("persone.json", pp + "/abilitazioni", "[{\"tipo\": \"D\", \"scadenza\": \"2026-11-15\"}, {\"tipo\": \"CQC-P\", \"scadenza\": \"2027-01-31\"}]");
        imposta("persone.json", pp + "/autorizzazioni", "[]");
        imposta("persone.json", pp + "/competenze", "[]");
        imposta("persone.json", pp + "/competenze", "[\"PEDANA\", \"INFANZIA\"]");
        imposta("persone.json", pp + "/disponibilita", "[{\"giorni\": [\"lunedi\", \"martedi\"], \"dalle\": \"08:00\", \"alle\": \"12:00\"}]");
        imposta("persone.json", pp + "/preferenze", "[{\"tipo\": \"giorni_liberi\", \"giorni\": [\"lunedi\", \"giovedi\"]}]");
        const std::string codice = persone.at("persone")[i].at("codice").get<std::string>();
        imposta("assenze.json", "/assenze/0", "{\"persona\": \"" + codice + "\", \"tipo\": \"FERIE\", \"dal\": \"2026-10-19\", \"al\": \"2026-11-30\"}");
    }
    const JsonDati luoghi = JsonDati::parse(demo.file.at("luoghi.json"));
    for (std::size_t i = 0; i < luoghi.at("luoghi_privati").size(); ++i)
        out.push_back({"TOGLI", "luoghi.json", "/luoghi_privati/" + std::to_string(i) + "/coordinate", ""});
    return out;
}

}  // namespace

namespace {

// I problemi di chi ha tutti i dati (pieno) e quelli dello stesso pacchetto per un utente con meno permessi (ridotto), visti
// come li vede quell'utente (problemi_per_giorno): ogni giorno di un problema mostrato e' vero, lo trova anche chi ha tutti i
// dati (K-017: anche quelli certi dei turni senza i dati particolari); ogni problema di chi ha tutti i dati, che l'utente puo'
// verificare, e' mostrato oppure (K-017) contato tra i non verificati. Le differenze vanno in diversi (controllo -> esempio).
void confronta_problemi(const ProblemiPerGiorno& pieno, const ProblemiPerGiorno& ridotto, std::map<std::string, std::string>& diversi) {
    for (const std::string& p : ridotto.mostrati)
        if (!pieno.mostrati.count(p)) diversi[p.substr(0, p.find('/')) + " (in piu')"] = p;
    const auto larga = [](const std::string& testo) {
        // testo = "K-CTR-nnn/v file punt k=v:n ... giorno=AAAA-MM-GG": la chiave larga dello stesso problema.
        std::string k = testo.substr(0, testo.find('/'));
        for (const char* nome : {" turno=", " persona=", " mezzo="}) {
            const std::size_t i = testo.find(nome);
            if (i != std::string::npos) k += testo.substr(i, testo.find(':', i) - i);
        }
        return k + " " + testo.substr(testo.rfind("giorno=") + 7);
    };
    for (const std::string& p : pieno.mostrati)
        if (!ridotto.mostrati.count(p) && !ridotto.non_verificati.count(larga(p))) diversi[p.substr(0, p.find('/')) + " (manca)"] = p;
    for (const std::string& p : pieno.non_verificati)
        if (!ridotto.non_verificati.count(p)) diversi[p.substr(0, p.find(' ')) + " (non verificato, manca)"] = p;
}

// Il corpo della prova del "non verificato": il demo, le modifiche delle prove sul programma e quelle mirate ai dati
// riservati. Il pacchetto i si costruisce solo quando serve (pacchetto(i)): un pezzo costruisce soltanto i suoi.
struct CorpoNonVerificati {
    InMemoria demo;
    std::vector<Modifica> modifiche;
    std::size_t quanti() const { return modifiche.size() + 1; }
    std::optional<InMemoria> pacchetto(std::size_t i) const { return i == 0 ? std::optional<InMemoria>(demo) : modificato(demo, modifiche[i - 1]); }
};

CorpoNonVerificati corpo_non_verificati() {
    CorpoNonVerificati c{demo_in_chiaro(), modifiche_delle_prove()};
    for (Modifica& m : modifiche_dei_dati_riservati(c.demo)) c.modifiche.push_back(std::move(m));
    return c;
}

// K-036: con i sanitizer la prova su tutto il corpo durava piu' di 45 minuti per tipo di utente; ora il corpo si divide in
// kPezziNonVerificati pezzi, ognuno una prova. La divisione e' QUESTA funzione sola, usata dai pezzi e dalla prova sul corpo
// (Unione.NonVerificatiCorpoDiviso), che controlla che ogni pacchetto stia in un pezzo solo.
constexpr std::size_t kPezziNonVerificati = 8;
constexpr int kUsatiMinimiPerPezzo = 30;   // un pezzo che non prende (quasi) nessun pacchetto non passa mai in silenzio
bool nel_pezzo(std::size_t pacchetto, std::size_t pezzo) { return pacchetto % kPezziNonVerificati == pezzo; }

// Il pacchetto si puo' usare nella prova se ha la forma valida e si chiude con gli stessi dati (non si potrebbe chiudere, es.,
// con codici ripetuti). Se si', dice il pacchetto chiuso e la lettura con tutti i permessi.
struct Usabile {
    Chiuso c;
    std::optional<Lettura> piena;
};
std::optional<Usabile> usabile(const std::optional<InMemoria>& x) {
    if (!x) return std::nullopt;
    const Lettura chiaro = leggi_pacchetto(*x);
    if (!chiaro.forma_valida()) return std::nullopt;
    Usabile u{chiudi(*x), std::nullopt};
    const ValoriCassaforte tutti = valori(u.c, {true, true});
    u.piena.emplace(leggi_pacchetto(u.c.normali, &tutti));
    std::string differenza;
    if (!chiusura::stessi_dati(chiaro, *u.piena, differenza)) return std::nullopt;
    return u;
}

// Per un tipo di utente e un pezzo del corpo: su ogni pacchetto del pezzo i problemi che l'utente puo' verificare sono
// esattamente quelli che trova chi ha tutti i permessi. Se un controllo usasse una classe che l'utente non legge senza
// dichiararlo nel catalogo, qui un problema mancherebbe o sarebbe in piu'. Restituisce le differenze (vuoto = tutto bene).
std::map<std::string, std::string> differenze_per(const Visibilita& v, std::size_t pezzo, int& usati) {
    const CorpoNonVerificati corpo = corpo_non_verificati();
    std::map<std::string, std::string> diversi;   // controllo -> un esempio
    usati = 0;
    for (std::size_t i = 0; i < corpo.quanti(); ++i) {
        if (!nel_pezzo(i, pezzo)) continue;
        const std::optional<Usabile> u = usabile(corpo.pacchetto(i));
        if (!u) continue;
        ++usati;
        const ValoriCassaforte vv = valori(u->c, v);
        confronta_problemi(problemi_per_giorno(*u->piena, v), problemi_per_giorno(leggi_pacchetto(u->c.normali, &vv), v), diversi);
    }
    return diversi;
}

std::string testo(const std::map<std::string, std::string>& d) {
    std::string t;
    for (const auto& [k, esempio] : d) t += "   " + k + "   es. " + esempio.substr(0, 200) + "\n";
    return t;
}

// K-037, punto 0: i pezzi che GoogleTest ha davvero registrato per Unione/NonVerificatiDichiarati, per tipo di utente (il nome della prova
// senza "/n") e con il valore del parametro (il pezzo). Un Range sbagliato nell'INSTANTIATE (es. 0-6 invece di 0-7, o 1-8) lascerebbe un
// pezzo senza prova senza che nessuna prova lo dica: i nomi "/0" ... "/n" contano le istanze, il valore del parametro dice quale pezzo.
std::map<std::string, std::multiset<std::string>> pezzi_registrati() {
    std::map<std::string, std::multiset<std::string>> out;
    const ::testing::UnitTest& u = *::testing::UnitTest::GetInstance();
    for (int i = 0; i < u.total_test_suite_count(); ++i) {
        const ::testing::TestSuite& s = *u.GetTestSuite(i);
        if (std::string(s.name()) != "Unione/NonVerificatiDichiarati") continue;
        for (int j = 0; j < s.total_test_count(); ++j) {
            const ::testing::TestInfo& t = *s.GetTestInfo(j);
            const std::string nome = t.name();
            out[nome.substr(0, nome.find('/'))].insert(t.value_param() ? t.value_param() : "");
        }
    }
    return out;
}

}  // namespace

// La divisione del corpo e il numero dei pacchetti usati (prima del K-036 la verifica "piu' di 300" stava in ognuna delle tre
// prove; non dipende dai permessi, quindi si fa una volta qui): ogni pacchetto sta in un pezzo solo, in tutto se ne usano piu'
// di 300 e ogni pezzo ne usa almeno kUsatiMinimiPerPezzo. Dal K-037 (punto 0) anche i pezzi registrati: per ognuno dei tre tipi di
// utente esattamente i pezzi 0 ... kPezziNonVerificati - 1, una volta ciascuno.
TEST(Unione, NonVerificatiCorpoDiviso) {
    std::multiset<std::string> attesi;
    for (std::size_t p = 0; p < kPezziNonVerificati; ++p) attesi.insert(std::to_string(p));
    const std::map<std::string, std::multiset<std::string>> registrati = pezzi_registrati();
    for (const char* tipo : {"SenzaParticolari", "SenzaPersonali", "SenzaPermessi"}) {
        const auto it = registrati.find(tipo);
        if (it == registrati.end()) {
            ADD_FAILURE() << "nessun pezzo registrato per NonVerificatiDichiarati." << tipo;
            continue;
        }
        std::string visti;
        for (const std::string& x : it->second) visti += " " + x;
        EXPECT_EQ(it->second, attesi) << "NonVerificatiDichiarati." << tipo << ": pezzi registrati" << visti << " invece di 0 ... "
                                      << kPezziNonVerificati - 1;
    }
    EXPECT_EQ(registrati.size(), 3u) << "tipi di utente registrati diversi dai tre attesi";

    const CorpoNonVerificati corpo = corpo_non_verificati();
    std::vector<int> usati_per_pezzo(kPezziNonVerificati, 0);
    int usati = 0;
    for (std::size_t i = 0; i < corpo.quanti(); ++i) {
        std::vector<std::size_t> pezzi;
        for (std::size_t p = 0; p < kPezziNonVerificati; ++p)
            if (nel_pezzo(i, p)) pezzi.push_back(p);
        ASSERT_EQ(pezzi.size(), 1u) << "il pacchetto " << i << " del corpo sta in " << pezzi.size() << " pezzi";
        if (!usabile(corpo.pacchetto(i))) continue;
        ++usati;
        ++usati_per_pezzo[pezzi.front()];
    }
    EXPECT_GT(usati, 300);
    for (std::size_t p = 0; p < kPezziNonVerificati; ++p)
        EXPECT_GE(usati_per_pezzo[p], kUsatiMinimiPerPezzo) << "pezzo " << p;
}

// Un pezzo del corpo per ogni tipo di utente con meno permessi (il parametro e' il pezzo, da 0 a kPezziNonVerificati - 1).
class NonVerificatiDichiarati : public ::testing::TestWithParam<std::size_t> {};

TEST_P(NonVerificatiDichiarati, SenzaParticolari) {
    int usati = 0;
    const auto d = differenze_per({true, false}, GetParam(), usati);
    EXPECT_GE(usati, kUsatiMinimiPerPezzo);
    EXPECT_TRUE(d.empty()) << testo(d);
}

TEST_P(NonVerificatiDichiarati, SenzaPersonali) {
    int usati = 0;
    const auto d = differenze_per({false, true}, GetParam(), usati);
    EXPECT_GE(usati, kUsatiMinimiPerPezzo);
    EXPECT_TRUE(d.empty()) << testo(d);
}

TEST_P(NonVerificatiDichiarati, SenzaPermessi) {
    int usati = 0;
    const auto d = differenze_per({false, false}, GetParam(), usati);
    EXPECT_GE(usati, kUsatiMinimiPerPezzo);
    EXPECT_TRUE(d.empty()) << testo(d);
}

INSTANTIATE_TEST_SUITE_P(Unione, NonVerificatiDichiarati, ::testing::Range<std::size_t>(0, kPezziNonVerificati));

// --- Unione per codice, mai per posizione -------------------------------------------------------------------------------

namespace {

JsonDati documento(const InMemoria& m, const std::string& file) { return JsonDati::parse(m.file.at(file)); }
void metti(InMemoria& m, const std::string& file, const JsonDati& d) { m.file[file] = d.dump(2); }

std::set<std::string> codici(const Lettura& l) {
    std::set<std::string> c;
    for (const auto& p : l.problemi) c.insert(definizione_controllo(p.check).codice + " " + p.where.file);
    return c;
}

const JsonDati& per_codice(const JsonDati& elenco, const std::string& codice) {
    for (const JsonDati& x : elenco)
        if (x.at("codice") == codice) return x;
    throw std::logic_error("codice non trovato: " + codice);
}

}  // namespace

// Riordinare le persone nel file normale: ogni nome resta con il suo codice.
TEST(Unione, RiordinoNonCambiaNulla) {
    const InMemoria chiaro = demo_in_chiaro();
    const Lettura originale = leggi_pacchetto(chiaro);
    Chiuso c = chiudi(chiaro);
    JsonDati persone = documento(c.normali, "persone.json");
    std::reverse(persone["persone"].begin(), persone["persone"].end());
    metti(c.normali, "persone.json", persone);
    JsonDati assegnazioni = documento(c.normali, "assegnazioni.json");
    std::reverse(assegnazioni["assegnazioni"].begin(), assegnazioni["assegnazioni"].end());
    metti(c.normali, "assegnazioni.json", assegnazioni);
    JsonDati servizi = documento(c.normali, "servizi.json");
    for (JsonDati& sv : servizi["servizi"])
        for (JsonDati& g : sv["domanda"]["gruppi"]) std::reverse(g["fermate"].begin(), g["fermate"].end());
    metti(c.normali, "servizi.json", servizi);
    const ValoriCassaforte tutti = valori(c, {true, true});
    const Lettura l = leggi_pacchetto(c.normali, &tutti);
    ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
    // Nomi e note seguono i codici e le chiavi.
    const JsonDati& prima = originale.documenti.at("persone.json").at("persone");
    const JsonDati& dopo = l.documenti.at("persone.json").at("persone");
    for (const JsonDati& x : prima) EXPECT_EQ(per_codice(dopo, x.at("codice").get<std::string>()), x);
    std::multiset<std::string> note_prima, note_dopo;
    for (const JsonDati& a : originale.documenti.at("assegnazioni.json").at("assegnazioni"))
        note_prima.insert(a.at("turno").get<std::string>() + a.at("data").get<std::string>() + a.value("nota", ""));
    for (const JsonDati& a : l.documenti.at("assegnazioni.json").at("assegnazioni"))
        note_dopo.insert(a.at("turno").get<std::string>() + a.at("data").get<std::string>() + a.value("nota", ""));
    EXPECT_EQ(note_prima, note_dopo);
    // Le carrozzine seguono la fermata (luogo), non la posizione.
    const auto carrozzine = [](const Lettura& x) {
        std::multiset<std::string> m;
        for (const JsonDati& sv : x.documenti.at("servizi.json").at("servizi"))
            for (const JsonDati& g : sv.at("domanda").at("gruppi"))
                for (const JsonDati& f : g.at("fermate"))
                    m.insert(g.at("codice").get<std::string>() + f.at("luogo").get<std::string>() + std::to_string(f.value("carrozzine", -1)));
        return m;
    };
    EXPECT_EQ(carrozzine(originale), carrozzine(l));
}

// Un elemento tolto o con il codice cambiato dopo la chiusura: i suoi valori non trovano posto (K-CTR-094) e il file non si
// usa; mai il nome di una persona su un'altra.
TEST(Unione, ElementoToltoOCambiato) {
    for (const std::string& come : {std::string("tolto"), std::string("cambiato")}) {
        Chiuso c = chiudi(demo_in_chiaro());
        JsonDati persone = documento(c.normali, "persone.json");
        if (come == "tolto") persone["persone"].erase(1);
        else persone["persone"][1]["codice"] = "P-NUOVO";
        metti(c.normali, "persone.json", persone);
        const ValoriCassaforte tutti = valori(c, {true, true});
        const Lettura l = leggi_pacchetto(c.normali, &tutti);
        EXPECT_FALSE(l.forma_valida()) << come;
        EXPECT_TRUE(codici(l).count("K-CTR-094 persone.json")) << come << "\n" << elenco_problemi(l.problemi);
        EXPECT_FALSE(l.usato("persone.json"));
    }
}

// Una riga senza codice (assegnazione del giorno) con la data cambiata: la sua nota non trova posto.
TEST(Unione, RigaSenzaCodiceCambiata) {
    Chiuso c = chiudi(demo_in_chiaro());
    JsonDati a = documento(c.normali, "assegnazioni.json");
    a["assegnazioni"][0]["data"] = "2027-01-04";
    metti(c.normali, "assegnazioni.json", a);
    const ValoriCassaforte tutti = valori(c, {true, true});
    const Lettura l = leggi_pacchetto(c.normali, &tutti);
    EXPECT_TRUE(codici(l).count("K-CTR-094 assegnazioni.json")) << elenco_problemi(l.problemi);
}

// Un valore sia nella cassaforte sia in chiaro: K-CTR-095. Un valore nuovo solo in chiaro accanto alla cassaforte: avviso
// K-CTR-096 (dati in chiaro).
TEST(Unione, ValoreDoppioEValoreInChiaro) {
    Chiuso c = chiudi(demo_in_chiaro());
    JsonDati persone = documento(c.normali, "persone.json");
    persone["persone"][0]["nome"] = "Nome scritto in chiaro";
    metti(c.normali, "persone.json", persone);
    const ValoriCassaforte tutti = valori(c, {true, true});
    Lettura l = leggi_pacchetto(c.normali, &tutti);
    EXPECT_TRUE(codici(l).count("K-CTR-095 persone.json")) << elenco_problemi(l.problemi);

    Chiuso d = chiudi(demo_in_chiaro());
    JsonDati assegnazioni = documento(d.normali, "assegnazioni.json");
    JsonDati nuova = assegnazioni["assegnazioni"][0];
    nuova["data"] = "2027-01-05";
    nuova["nota"] = "Nota scritta dopo la chiusura.";
    assegnazioni["assegnazioni"].push_back(nuova);
    metti(d.normali, "assegnazioni.json", assegnazioni);
    const ValoriCassaforte tutti_d = valori(d, {true, true});
    l = leggi_pacchetto(d.normali, &tutti_d);
    EXPECT_TRUE(codici(l).count("K-CTR-096 ")) << elenco_problemi(l.problemi);
    EXPECT_EQ(l.in_chiaro.personali, 1u);
}

// Le assenze (elementi tutti personali) vanno intere nella cassaforte: nel file normale l'elenco resta vuoto. I dati
// personali dei passeggeri legati al centro diurno sono particolari e stanno nella sezione dei legati: li legge solo chi ha
// tutti e due i permessi (aggiunta 1 del K-010).
TEST(Unione, AssenzeIntereEPasseggeriLegati) {
    const Chiuso c = chiudi(demo_in_chiaro());
    EXPECT_EQ(documento(c.normali, "assenze.json").at("assenze"), JsonDati::array());
    bool nome_legato = false, nome_libero = false;
    for (const Voce& v : c.voci) {
        if (v.file != "servizi.json" || v.campo != "nome" || v.percorso.size() < 7) continue;
        const std::string codice = v.percorso.back().value("codice", "");
        if (codice == "P-D1") nome_legato = v.classe == Classe::Particolare && v.legato;
        if (codice == "P-A1") nome_libero = v.classe == Classe::Personale && !v.legato;
    }
    EXPECT_TRUE(nome_legato);
    EXPECT_TRUE(nome_libero);
    // Chi ha i soli dati personali non vede il nome di P-D1, ma vede quello di P-A1.
    const ValoriCassaforte pers = valori(c, {true, false});
    const Lettura l = leggi_pacchetto(c.normali, &pers);
    ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
    const std::string servizi = l.documenti.at("servizi.json").dump();
    EXPECT_EQ(servizi.find("Bianchi Luca"), std::string::npos);
    EXPECT_NE(servizi.find("Rossi Giulia"), std::string::npos);
    EXPECT_EQ(l.documenti.at("assenze.json").at("assenze").size(), 3u);
    // Chi ha i soli particolari: niente assenze, e nemmeno il nome di P-D1 (e' un dato personale).
    const ValoriCassaforte part = valori(c, {false, true});
    const Lettura lp = leggi_pacchetto(c.normali, &part);
    ASSERT_TRUE(lp.forma_valida()) << elenco_problemi(lp.problemi);
    EXPECT_EQ(lp.documenti.at("assenze.json").at("assenze"), JsonDati::array());
    EXPECT_EQ(lp.documenti.at("servizi.json").dump().find("Bianchi Luca"), std::string::npos);
    EXPECT_EQ(lp.documenti.at("servizi.json").dump().find("Rossi Giulia"), std::string::npos);
    // Chi ha tutti e due i permessi legge tutti e due i nomi.
    const ValoriCassaforte tutti = valori(c, {true, true});
    const Lettura lt = leggi_pacchetto(c.normali, &tutti);
    ASSERT_TRUE(lt.forma_valida()) << elenco_problemi(lt.problemi);
    EXPECT_NE(lt.documenti.at("servizi.json").dump().find("Bianchi Luca"), std::string::npos);
    EXPECT_NE(lt.documenti.at("servizi.json").dump().find("Rossi Giulia"), std::string::npos);
}

// Cassaforte mancante, non dichiarata, di un'altra chiusura; valori per un file che non c'e'.
TEST(Unione, CassaforteMancanteNonDichiarataOAltraChiusura) {
    Chiuso c = chiudi(demo_in_chiaro());
    InMemoria senza = c.normali;
    senza.file.erase("cassaforte.kzc");
    Lettura l = leggi_pacchetto(senza);
    EXPECT_TRUE(codici(l).count("K-CTR-091 pacchetto.json")) << elenco_problemi(l.problemi);
    EXPECT_FALSE(l.forma_valida());

    InMemoria non_dichiarata = c.normali;
    JsonDati m = documento(non_dichiarata, "pacchetto.json");
    m["cassaforte"] = false;
    metti(non_dichiarata, "pacchetto.json", m);
    l = leggi_pacchetto(non_dichiarata);
    EXPECT_TRUE(codici(l).count("K-CTR-092 pacchetto.json")) << elenco_problemi(l.problemi);

    ValoriCassaforte tutti = valori(c, {true, true});
    tutti.generazione = 2;
    l = leggi_pacchetto(c.normali, &tutti);
    EXPECT_TRUE(codici(l).count("K-CTR-093 pacchetto.json")) << elenco_problemi(l.problemi);

    InMemoria senza_assegnazioni = c.normali;
    senza_assegnazioni.file.erase("assegnazioni.json");
    const ValoriCassaforte t2 = valori(c, {true, true});
    l = leggi_pacchetto(senza_assegnazioni, &t2);
    EXPECT_TRUE(codici(l).count("K-CTR-094 assegnazioni.json")) << elenco_problemi(l.problemi);
}

// Dati personali in chiaro in un pacchetto che non dice "dati_inventati": avviso K-CTR-096; il demo (dati inventati) no.
TEST(Unione, DatiInChiaroSenzaDatiInventati) {
    InMemoria chiaro = demo_in_chiaro();
    EXPECT_FALSE(codici(leggi_pacchetto(chiaro)).count("K-CTR-096 "));
    JsonDati m = documento(chiaro, "pacchetto.json");
    m.erase("dati_inventati");
    metti(chiaro, "pacchetto.json", m);
    const Lettura l = leggi_pacchetto(chiaro);
    EXPECT_TRUE(codici(l).count("K-CTR-096 ")) << elenco_problemi(l.problemi);
    EXPECT_TRUE(l.forma_valida());   // e' un avviso
}

// Il conteggio dei valori della separazione e' quello di kzero controlla (una regola sola).
TEST(Unione, StessaRegolaDelConteggio) {
    const Lettura l = leggi_pacchetto(demo_in_chiaro());
    const chiusura::Separazione s = chiusura::separa(l);
    std::size_t p = 0, q = 0;
    for (const auto& [file, x] : l.riservati) {
        p += x.personali;
        q += x.particolari;
    }
    EXPECT_EQ(s.contenuto.valori.personali, p);
    EXPECT_EQ(s.contenuto.valori.particolari, q);
    for (const auto& [file, doc] : s.normali) {
        if (file == "pacchetto.json") continue;
        const FileDati* f = file_dati_per_nome(file);
        const ValoriPerClasse rimasti = conta_valori(doc, f->schema, l.versioni.at(file));
        EXPECT_EQ(rimasti.personali + rimasti.particolari, 0u) << file;
    }
}

// --- K-011 aggiunta 2: i comandi con i permessi parziali, su tutti i pacchetti delle prove --------------------------------
// La separazione dei dati segue gli schemi (classi.hpp): ogni campo personale o particolare, anche quelli che verranno,
// arriva a un utente con permessi parziali solo se ne ha il permesso. La prova legge ogni pacchetto delle prove come lo
// riceve chi ha solo i dati personali, chi ha solo i particolari (niente legati) e chi li ha tutti, e lancia kzero controlla,
// kzero giornata e kzero ore: mai un errore interno. Perche' valga anche per i campi futuri, controlla prima che ogni campo
// personale o particolare degli schemi compaia in almeno uno dei pacchetti (altrimenti: aggiungerlo al pacchetto di prova
// dei servizi del K-012, tests/strumenti/genera_k012.py, che comprende quello degli orari del K-011).

namespace {

InMemoria da_cartella(const std::string& cartella) {
    InMemoria m;
    const CartellaSuDisco d(cartella);
    for (const Sorgente::Voce& v : d.voci())
        if (!v.cartella) m.file[v.nome] = d.leggi(v.nome, kMassimoByteFile).testo;
    return m;
}

struct PacchettoDiProva {
    std::string nome;
    InMemoria chiaro;
};

// K-019: il demo con i profili di lettura, i codici esterni e l'elenco utenti di prova (tests/esempi/k019-elenco: un utente
// attivo, uno sospeso con nota, fermata non riconosciuta e sblocco, uno della scuola al centro diurno, legato).
InMemoria pacchetto_k019() {
    const std::string prove = KZERO_CARTELLA_PROVE;
    InMemoria m = da_cartella(prove + "/../esempi/demo");
    const std::string k019 = prove + "/esempi/k019-elenco/";
    const auto testo = [](const std::string& f) {
        std::ifstream in(f, std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        return s.str();
    };
    const JsonDati codici = JsonDati::parse(testo(k019 + "codici_esterni.json"));
    for (const char* f : {"scuole", "luoghi"}) {
        JsonDati d = JsonDati::parse(m.file.at(std::string(f) + ".json"));
        for (JsonDati& x : d.at(f)) {
            const std::string c = x.at("codice").get<std::string>();
            if (!codici.at(f).contains(c)) continue;
            if (!x.contains("codici_esterni")) x["codici_esterni"] = JsonDati::array();
            for (const JsonDati& e : codici.at(f).at(c)) x["codici_esterni"].push_back(e);
        }
        m.file[std::string(f) + ".json"] = d.dump(2);
    }
    m.file["profili_elenchi.json"] = testo(k019 + "profili_elenchi.json");
    m.file["elenco_utenti.json"] = testo(k019 + "elenco_utenti.json");
    return m;
}

// K-020: lo stesso pacchetto con l'elenco della versione 2 (colonne degli orari e modifiche a mano con i valori di prima).
InMemoria pacchetto_k020() {
    InMemoria m = pacchetto_k019();
    std::ifstream in(std::string(KZERO_CARTELLA_PROVE) + "/esempi/k020-elenco/elenco_utenti.json", std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    m.file["elenco_utenti.json"] = s.str();
    return m;
}

std::vector<PacchettoDiProva> pacchetti_delle_prove() {
    const std::string prove = KZERO_CARTELLA_PROVE;
    std::vector<PacchettoDiProva> out;
    for (const char* c : {"/../esempi/demo", "/../esempi/demo-numeri", "/esempi/k011-orari", "/esempi/k012-servizi", "/esempi/k007-demo",
                          "/esempi/k007-demo-numeri"})
        out.push_back({c, da_cartella(prove + c)});
    return out;
}

// I campi marcati personali o particolari di uno schema (marcatura scritta sul campo o sulla sua definizione), come
// percorsi con "[]" per gli elementi degli elenchi. Si seguono properties, items, oneOf, anyOf e allOf.
void campi_riservati(const JsonDati& radice, const JsonDati& nodo, const std::string& percorso, std::set<std::string>& out, int prof) {
    if (prof > 40 || !nodo.is_object()) return;
    const JsonDati& def = SchemiDati::risolvi(radice, nodo);
    for (const JsonDati* x : {&nodo, &def}) {
        const auto c = x->find("x-kzero-classe");
        if (c != x->end() && c->is_string() && c->get<std::string>() != "comune" && !percorso.empty()) out.insert(percorso);
    }
    if (!def.is_object()) return;
    if (const auto props = def.find("properties"); props != def.end() && props->is_object())
        for (const auto& [k, v] : props->items()) campi_riservati(radice, v, percorso + "/" + k, out, prof + 1);
    if (const auto items = def.find("items"); items != def.end() && items->is_object())
        campi_riservati(radice, *items, percorso + "/[]", out, prof + 1);
    for (const char* k : {"oneOf", "anyOf", "allOf"})
        if (const auto alt = def.find(k); alt != def.end() && alt->is_array())
            for (const JsonDati& a : *alt) campi_riservati(radice, a, percorso, out, prof + 1);
}

// I percorsi che un documento usa davvero (gli stessi "[]").
void percorsi_usati(const JsonDati& v, const std::string& percorso, std::set<std::string>& out) {
    if (v.is_object()) {
        for (const auto& [k, x] : v.items()) {
            out.insert(percorso + "/" + k);
            percorsi_usati(x, percorso + "/" + k, out);
        }
    } else if (v.is_array() && !v.empty()) {
        out.insert(percorso + "/[]");
        for (const JsonDati& x : v) percorsi_usati(x, percorso + "/[]", out);
    }
}

std::string nome_dell_errore(const ErroreKZero& e) { return e.definizione().codice + ": " + e.messaggio(); }

// Lancia un comando su un pacchetto gia' letto: true se finisce senza un errore interno (un errore K-ERR dei dati o dei
// parametri va bene: e' una risposta del programma); altrimenti scrive cosa e' successo in "dove".
bool senza_errore_interno(const std::function<Risultato()>& comando, const std::string& dove, std::string& errori) {
    try {
        const Risultato r = comando();
        if (r.codice == static_cast<int>(CodiceUscita::ErroreInterno)) {
            errori += dove + ": uscita 3\n";
            return false;
        }
    } catch (const ErroreKZero& e) {
        if (e.definizione().errore == Errore::ErroreInterno) {
            errori += dove + ": " + nome_dell_errore(e) + "\n";
            return false;
        }
    } catch (const std::exception& e) {
        errori += dove + ": eccezione " + e.what() + "\n";
        return false;
    }
    return true;
}

}  // namespace

// Un elemento marcato intero (es. un'assenza) va nella cassaforte tutto nella sua classe: non puo' contenere campi marcati con
// l'altra classe riservata, che finirebbero a chi non ha il loro permesso (K-011 aggiunta 2). Un campo personale dentro un
// campo particolare invece si separa e va tra i legati (classi.hpp).
namespace {
void elementi_interi(const JsonDati& radice, const JsonDati& nodo, const std::string& percorso, const std::string& intero,
                     const std::string& classe_intero, std::string& errori, int prof) {
    if (prof > 40 || !nodo.is_object()) return;
    const JsonDati& def = SchemiDati::risolvi(radice, nodo);
    std::string classe;
    for (const JsonDati* x : {&def, &nodo}) {
        const auto c = x->find("x-kzero-classe");
        if (c != x->end() && c->is_string()) classe = c->get<std::string>();
    }
    if (!intero.empty() && !classe.empty() && classe != "comune" && classe != classe_intero)
        errori += percorso + " (" + classe + ") dentro l'elemento intero " + intero + " (" + classe_intero + ")\n";
    if (!def.is_object()) return;
    if (const auto props = def.find("properties"); props != def.end() && props->is_object())
        for (const auto& [k, v] : props->items()) elementi_interi(radice, v, percorso + "/" + k, intero, classe_intero, errori, prof + 1);
    if (const auto items = def.find("items"); items != def.end() && items->is_object()) {
        std::string ci;
        const JsonDati& di = SchemiDati::risolvi(radice, *items);
        for (const JsonDati* x : {&di, &*items}) {
            const auto c = x->find("x-kzero-classe");
            if (c != x->end() && c->is_string()) ci = c->get<std::string>();
        }
        const bool marcato_intero = intero.empty() && !ci.empty() && ci != "comune";
        elementi_interi(radice, *items, percorso + "/[]", marcato_intero ? percorso + "/[]" : intero, marcato_intero ? ci : classe_intero,
                        errori, prof + 1);
    }
    for (const char* k : {"oneOf", "anyOf", "allOf"})
        if (const auto alt = def.find(k); alt != def.end() && alt->is_array())
            for (const JsonDati& a : *alt) elementi_interi(radice, a, percorso, intero, classe_intero, errori, prof + 1);
}
}  // namespace

TEST(Unione, ElementiInteriSenzaCampiDiUnAltraClasse) {
    std::string errori;
    for (const FileDati& f : file_dati())
        for (const int v : f.versioni) {
            const JsonDati* radice = SchemiDati::incorporati().schema(f.schema, v);
            ASSERT_NE(radice, nullptr) << f.schema;
            elementi_interi(*radice, *radice, f.schema + ".v" + std::to_string(v), "", "", errori, 0);
        }
    EXPECT_TRUE(errori.empty()) << errori;
}

// K-012: il nome e la nota di un committente privato vanno nella cassaforte; quelli di chi noleggia per andare in un luogo
// sensibile (nel demo CP-02, verso il centro diurno) tra i legati, gli altri (CP-01, il matrimonio) tra i personali. Riaperti,
// chi ha tutti e due i permessi li ha tutti; chi ha solo i personali solo quelli di CP-01; chi ha solo i particolari nessuno.
// Il codice resta nel file normale.
TEST(Unione, CommittentiPrivatiNellaCassaforte) {
    const std::string prove = KZERO_CARTELLA_PROVE;
    const Chiuso c = chiudi(da_cartella(prove + "/../esempi/demo"));
    std::map<std::string, std::string> trovate;   // "<codice>/<campo>" -> classe e legato
    for (const Voce& v : c.voci) {
        if (v.file != "committenti.json") continue;
        ASSERT_FALSE(v.percorso.empty());
        ASSERT_TRUE(v.percorso.front() == "committenti_privati") << v.percorso.dump();
        const std::string chiave = v.percorso.back().at("codice").get<std::string>() + "/" + v.campo;
        trovate[chiave] = std::string(v.classe == Classe::Particolare ? "particolare" : "personale") + (v.legato ? " legato" : "");
    }
    const std::map<std::string, std::string> attese = {
        {"CP-01/nome", "personale"}, {"CP-01/nota", "personale"}, {"CP-02/nome", "particolare legato"}};
    EXPECT_EQ(trovate, attese);
    const JsonDati normale = JsonDati::parse(c.normali.file.at("committenti.json"));
    EXPECT_EQ(normale.at("committenti_privati").dump(), R"([{"codice":"CP-01"},{"codice":"CP-02"}])");
    for (const auto& [v, nomi] : std::vector<std::pair<Visibilita, std::string>>{
             {Visibilita{true, true}, "CP-01:Galli Marta CP-02:Ferri Bruno "},
             {Visibilita{true, false}, "CP-01:Galli Marta CP-02: "},
             {Visibilita{false, true}, "CP-01: CP-02: "}}) {
        const ValoriCassaforte x = valori(c, v);
        const Lettura l = leggi_pacchetto(c.normali, &x);
        ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
        std::string visti;
        for (const kzero::Client& k : l.pacchetto.clients)
            if (k.is_private) visti += k.code + ":" + k.name + " ";
        EXPECT_EQ(visti, nomi);
    }
}

// K-019: l'elenco utenti nella cassaforte. Nome, casa, classe, sezione, nota dello stato e testo della fermata sono personali;
// di chi va in un luogo sensibile (la scuola al centro diurno) nome e casa stanno tra i legati. Nei file normali solo codici,
// stato, scuola, tratte, orari, sblocchi. Ogni utente della cassaforte legge solo quello che puo'.
// K-031 (D3): nella cassaforte ogni dato personale delle schede persona (nome, testi e indirizzi dei lati, chi ha autorizzato una consegna)
// sta tra i legati, i dati particolari (attrezzato, accompagnatore, tipo, consegne) tra i particolari; niente di tutto questo nel file
// normale. Chi apre solo i dati personali non riceve i nomi. Sabotaggio: le persone non legate (LegameSensibile senza le persone).
TEST(Unione, SchedePersonaNellaCassaforte) {
    namespace pe = kzero::prove::persone;
    Parametri c = pe::par("modulo di prova", "2026-09-12");
    c.persona = "PT-000001";
    c.dal = kzero::day_from_text("2026-09-14");
    c.al = kzero::day_from_text("2026-12-22");
    InMemoria chiaro;
    chiaro.file = pe::passo(pe::letto(), "consegna-persona", c, {"verso: ritorno", "luogo: casa", "documento: modulo di prova",
                                                                 "autorizzata da: genitore di prova"}).m.file;
    const Chiuso z = chiudi(chiaro);
    std::set<std::string> classi;
    int voci = 0;
    for (const Voce& v : z.voci) {
        if (v.file != "schede_persona.json") continue;
        ++voci;
        const std::string campo = v.campo.empty() ? std::string("(elemento)") : v.campo;
        if (v.classe == Classe::Personale) ADD_FAILURE() << "dato personale non legato: " << campo << " " << v.percorso.dump();
        classi.insert(campo + (v.legato ? " legato" : " particolare"));
    }
    EXPECT_GT(voci, 0);
    EXPECT_TRUE(classi.count("nome legato")) << voci;
    EXPECT_TRUE(classi.count("indirizzo legato"));
    EXPECT_TRUE(classi.count("testo legato"));
    EXPECT_TRUE(classi.count("attrezzato particolare"));
    const std::string normale = z.normali.file.at("schede_persona.json");
    for (const char* x : {"Rossi", "Bianchi", "Tigli", "Pradello", "Arcobaleno", "genitore di prova", "modulo di prova", "\"attrezzato\""})
        EXPECT_EQ(normale.find(x), std::string::npos) << x;
    for (const auto& [v, nomi] : std::vector<std::pair<Visibilita, std::string>>{
             {Visibilita{true, true}, "PT-000001:Rossi, Anna PT-000002:Bianchi, Luca PT-000003:Bianchi, Lucca PT-000004:Verdi, Marta "},
             {Visibilita{true, false}, "PT-000001: PT-000002: PT-000003: PT-000004: "},
             {Visibilita{false, true}, "PT-000001: PT-000002: PT-000003: PT-000004: "}}) {
        const ValoriCassaforte x = valori(z, v);
        const Lettura lv = leggi_pacchetto(z.normali, &x);
        ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
        std::string visti;
        for (const kzero::TransportedPerson& t : lv.pacchetto.transported) visti += t.code + ":" + t.name + " ";
        EXPECT_EQ(visti, nomi);
    }
}

// K-032: le deroghe alla finestra dei centri nella cassaforte. Tutte particolari (dicono un bisogno di salute); chi le ha autorizzate,
// personale dentro un dato particolare, tra i legati. Nel file normale nessuna deroga. Chi apre solo i dati personali non le riceve (voci
// non note); chi apre solo i particolari le riceve senza chi le ha autorizzate. Sabotaggio: le deroghe comuni nello schema.
TEST(Unione, DerogheNellaCassaforte) {
    namespace pe = kzero::prove::persone;
    namespace fi = kzero::prove::finestre;
    Parametri c = pe::par("telefonata (prova)", "2026-09-12");
    c.scheda = "SP-000001";
    c.dal = kzero::day_from_text("2026-09-14");
    c.al = kzero::day_from_text("2026-12-21");
    InMemoria chiaro;
    chiaro.file = pe::passo(fi::letto(), "deroga-persona", c, {"giorni: lunedi", "dalle: 09:30", "alle: 09:45",
                                                                "motivo: terapia del mattino (inventato)",
                                                                "autorizzata da: responsabile del centro (inventato)"}).m.file;
    const Chiuso z = chiudi(chiaro);
    std::set<std::string> classi;
    for (const Voce& v : z.voci) {
        if (v.file != "schede_persona.json" || v.percorso.empty() || v.percorso[0] != "deroghe") continue;
        const std::string campo = v.campo.empty() ? std::string("(elemento)") : v.campo;
        classi.insert(campo + (v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale"));
    }
    EXPECT_TRUE(classi.count("autorizzata_da legato")) << classi.size();
    for (const std::string& x : classi) EXPECT_TRUE(x.find("personale") == std::string::npos) << x;
    const std::string normale = z.normali.file.at("schede_persona.json");
    for (const char* x : {"terapia del mattino", "responsabile del centro", "09:45", "\"dalle\"", "\"autorizzata_da\""})
        EXPECT_EQ(normale.find(x), std::string::npos) << x;
    for (const auto& [v, attese] : std::vector<std::pair<Visibilita, std::string>>{
             {Visibilita{true, true}, "SP-000001 09:30-09:45 terapia del mattino (inventato) / responsabile del centro (inventato)"},
             {Visibilita{false, true}, "SP-000001 09:30-09:45 terapia del mattino (inventato) / "},
             {Visibilita{true, false}, "(non nota)"}}) {
        const ValoriCassaforte x = valori(z, v);
        const Lettura lv = leggi_pacchetto(z.normali, &x);
        ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
        std::string viste;
        for (const kzero::PersonDerogation& g : lv.pacchetto.person_derogations)
            viste += !g.known ? std::string("(non nota)")
                              : g.card + " " + kzero::text_from_minutes(g.from_time) + "-" + kzero::text_from_minutes(g.to_time) + " " +
                                    g.reason + " / " + g.authorized_by;
        EXPECT_EQ(viste, attese);
    }
}

// K-037: i visti sull'ora nella cassaforte. Il motivo e' particolare (puo' dire la salute): sta nella cassaforte, mai nel file normale; il
// resto del visto (giorno, dal, scheda servizio, passaggio, ore, data, riferimento, utente) e' comune e resta nel file normale. Chi apre solo i
// dati personali non riceve il motivo (non noto: mai la variante 17 di K-CTR-214); chi apre i particolari si'. Con --togli il motivo se ne va
// anche dalla cassaforte. Sabotaggi: il motivo comune nello schema; --togli che lascia il motivo.
TEST(Unione, VistiNellaCassaforte) {
    namespace le = kzero::prove::legami;
    namespace fs35 = kzero::prove::finestre_scheda;
    const auto passo = [](const le::PacchettoInMemoria& m, const char* comando, const char* righe, bool togli) {
        Parametri p = le::par();
        p.scheda = "SP-000010";
        if (std::string(comando) == "orario-visto") {
            p.giorno = "lunedi";
            p.togli = togli;
        }
        p.dal = kzero::day_from_text("2026-09-14");
        return le::passo(m, comando, p, righe ? std::vector<std::string>{righe} : std::vector<std::string>{}).m;
    };
    le::PacchettoInMemoria m = passo(fs35::legato(), "orario-persona", "tutti: confermato", false);
    m = passo(m, "orario-visto", "motivo: la famiglia preferisce cosi' (inventato)", false);
    const auto chiuso = [](const le::PacchettoInMemoria& x) {
        InMemoria chiaro;
        chiaro.file = x.file;
        return chiudi(chiaro);
    };
    const auto voci_dei_visti = [](const Chiuso& z) {
        std::set<std::string> out;
        for (const Voce& v : z.voci) {
            if (v.file != "schede_persona.json") continue;
            bool visto = false;
            for (const auto& x : v.percorso) visto = visto || (x.is_string() && x.get<std::string>() == "visti_ora");
            if (visto)
                out.insert((v.campo.empty() ? std::string("(elemento)") : v.campo) +
                           (v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale"));
        }
        return out;
    };
    const Chiuso z = chiuso(m);
    EXPECT_EQ(voci_dei_visti(z), (std::set<std::string>{"motivo particolare"}));
    const std::string normale = z.normali.file.at("schede_persona.json");
    EXPECT_EQ(normale.find("preferisce"), std::string::npos);
    EXPECT_NE(normale.find("\"visti_ora\""), std::string::npos);
    for (const auto& [v, atteso] : std::vector<std::pair<Visibilita, std::string>>{
             {Visibilita{true, true}, "lunedi 09:05/09:00 la famiglia preferisce cosi' (inventato)"},
             {Visibilita{false, true}, "lunedi 09:05/09:00 la famiglia preferisce cosi' (inventato)"},
             {Visibilita{true, false}, "lunedi 09:05/09:00 (non noto)"},
             {Visibilita{false, false}, "lunedi 09:05/09:00 (non noto)"}}) {
        const ValoriCassaforte x = valori(z, v);
        const Lettura lv = leggi_pacchetto(z.normali, &x);
        ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
        std::string visti;
        for (const kzero::PersonCard& c : lv.pacchetto.person_cards)
            for (const kzero::PersonTimeSeen& s : c.times_seen)
                visti += std::string(kzero::person_weekday_name(s.day)) + " " + kzero::text_from_minutes(s.card_time) + "/" +
                         kzero::text_from_minutes(s.company_time) + " " +
                         (!s.reason_known ? std::string("(non noto)") : s.reason ? *s.reason : std::string("(manca)"));
        EXPECT_EQ(visti, atteso);
        // Il motivo non noto non e' mai un motivo mancante (K-CTR-214 variante 17).
        std::vector<kzero::Problem> pr;
        kzero::check_person_links(lv.pacchetto, kzero::Index(lv.pacchetto), pr);
        for (const kzero::Problem& q : pr) EXPECT_FALSE(q.check == kzero::Check::PersonCardsInvalid && q.variant == 17);
    }
    // --togli: il visto e il suo motivo se ne vanno, anche dalla cassaforte.
    const Chiuso t = chiuso(passo(m, "orario-visto", nullptr, true));
    EXPECT_TRUE(voci_dei_visti(t).empty());
    EXPECT_EQ(t.normali.file.at("schede_persona.json").find("visti_ora"), std::string::npos);
    for (const Voce& v : t.voci) EXPECT_EQ(v.valore.dump().find("preferisce"), std::string::npos) << v.campo;
}

// K-033 (P15 dell'arbitro): nella cassaforte gli indirizzi delle case e dei punti in un luogo privato (nome, via, civico, frazione, comune,
// cap, coordinate in luoghi.json) stanno tra i legati anche senza luoghi sensibili; i codici (le case e i punti in schede_persona.json) sono
// comuni; il documento di un punto e' particolare e chi l'ha autorizzato, personale dentro un dato particolare, tra i legati. Nei file normali
// nessun indirizzo, nessun documento. Chi apre solo i dati personali non riceve gli indirizzi; chi apre solo i particolari riceve il documento
// ma non chi l'ha autorizzato. Sabotaggi: la casa legata solo quando e' sensibile (LegameSensibile senza le case delle schede persona); il
// documento comune nello schema.
// K-033: il pacchetto delle finestre (K-032) con la casa di PT-000001 scritta per intero (via, civico, frazione, comune, cap, coordinate) e il
// punto dai nonni con il documento (luoghi 3 e schede_persona 3). Dati inventati.
InMemoria pacchetto_k033() {
    namespace pe = kzero::prove::persone;
    namespace fi = kzero::prove::finestre;
    const auto per = [](const char* persona, const char* dal, const char* al) {
        Parametri c = pe::par("telefonata del 12/9 (prova)", "2026-09-12");
        c.persona = persona;
        c.dal = kzero::day_from_text(dal);
        if (al) c.al = kzero::day_from_text(al);
        return c;
    };
    auto m = pe::passo(fi::letto(), "casa-persona", per("PT-000001", "2026-09-14", nullptr),
                       {"casa: CASA-0001", "via: Via dei Castagni", "civico: 7", "frazione: Borgo di sopra", "comune: Pradello", "cap: 38099",
                        "coordinate: 46.4102, 11.0598"}).m;
    m = pe::passo(m, "punto-persona", per("PT-000001", "2026-09-14", "2027-06-30"),
                  {"verso: ritorno", "luogo: PP-05", "nome: casa dei nonni", "via: Via dei Tigli", "civico: 12", "comune: Pradello",
                   "giorni: mercoledi", "documento: modulo firmato dai genitori il 10/9 (inventato)",
                   "autorizzata da: la madre (inventato)"}).m;
    InMemoria chiaro;
    chiaro.file = m.file;
    return chiaro;
}

// Le case e i punti sono legati sempre (K-033, P9 e P15): anche con "porta_a_porta_sensibile" falso, quando la regola di prima (tutto il porta a
// porta del pacchetto) non li legherebbe. Sabotaggio: la casa legata solo con le regole di prima.
TEST(Unione, CaseEPuntiNellaCassaforte) {
    for (const bool porta_a_porta_sensibile : {true, false}) {
        SCOPED_TRACE(porta_a_porta_sensibile ? "porta_a_porta_sensibile vero" : "porta_a_porta_sensibile falso");
        InMemoria chiaro = pacchetto_k033();
        JsonDati m = JsonDati::parse(chiaro.file.at("pacchetto.json"));
        ASSERT_TRUE(m.at("impostazioni").at("porta_a_porta_sensibile").get<bool>());   // il demo: vero
        m["impostazioni"]["porta_a_porta_sensibile"] = porta_a_porta_sensibile;
        chiaro.file["pacchetto.json"] = m.dump(2);
        const Chiuso z = chiudi(chiaro);
        std::set<std::string> luoghi, schede;
        for (const Voce& v : z.voci) {
            const std::string campo = v.campo.empty() ? std::string("(elemento)") : v.campo;
            const std::string classe = v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale";
            if (v.file == "luoghi.json") {
                ASSERT_GE(v.percorso.size(), 2u) << v.percorso.dump();
                const std::string codice = v.percorso[1].at("codice").get<std::string>();
                if (codice == "CASA-0001" || codice == "PP-05") luoghi.insert(codice + "/" + campo + classe);
            } else if (v.file == "schede_persona.json" && !v.percorso.empty() && v.percorso[0] == "punti") {
                schede.insert(campo + classe);
            }
        }
        const std::set<std::string> attesi_luoghi = {
            "CASA-0001/cap legato",     "CASA-0001/civico legato", "CASA-0001/comune legato", "CASA-0001/coordinate legato",
            "CASA-0001/frazione legato", "CASA-0001/via legato",   "PP-05/civico legato",     "PP-05/comune legato",
            "PP-05/nome legato",        "PP-05/via legato"};
        EXPECT_EQ(luoghi, attesi_luoghi);
        const std::set<std::string> attese_schede = {"autorizzata_da legato", "testo particolare"};   // dentro "documento"
        EXPECT_EQ(schede, attese_schede);
        for (const char* f : {"luoghi.json", "schede_persona.json"}) {
            const std::string normale = z.normali.file.at(f);
            for (const char* x : {"Castagni", "Tigli", "Borgo di sopra", "38099", "46.4102", "casa dei nonni", "la madre", "modulo firmato"})
                EXPECT_EQ(normale.find(x), std::string::npos) << f << ": " << x;
        }
        // I codici restano comuni: la casa e il punto si vedono nel file normale.
        EXPECT_NE(z.normali.file.at("schede_persona.json").find("CASA-0001"), std::string::npos);
        EXPECT_NE(z.normali.file.at("schede_persona.json").find("PP-05"), std::string::npos);
        for (const auto& [v, atteso] : std::vector<std::pair<Visibilita, std::string>>{
                 {Visibilita{true, true}, "CASA-0001:Via dei Castagni 7 PP-05:Via dei Tigli 12 | modulo firmato dai genitori il 10/9 (inventato) / la madre (inventato)"},
                 {Visibilita{true, false}, "CASA-0001: PP-05: | (non noto)"},
                 {Visibilita{false, true}, "CASA-0001: PP-05: | modulo firmato dai genitori il 10/9 (inventato) / "}}) {
            const ValoriCassaforte x = valori(z, v);
            const Lettura lv = leggi_pacchetto(z.normali, &x);
            ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
            std::string visti;
            for (const kzero::Place& l : lv.pacchetto.places)
                if (l.code == "CASA-0001" || l.code == "PP-05") visti += l.code + ":" + l.street + (l.number.empty() ? "" : " " + l.number) + " ";
            visti += "|";
            for (const kzero::PersonPoint& pt : lv.pacchetto.person_points)
                visti += !pt.document_known ? std::string(" (non noto)") : " " + pt.document + " / " + pt.authorized_by;
            EXPECT_EQ(visti, atteso);
        }
    }
}

// K-034, punto 0 (difetto E1 trovato dall'arbitro): dopo "kzero punto-persona --punto PU --togli" il luogo privato del punto non resta senza
// legame. Porta a porta non sensibile. 1) Nessuno lo usa: se ne va, e nella cassaforte e nei file normali non c'e' piu' niente di lui. 2) E'
// anche il punto di un'altra persona: resta, e i suoi campi restano legati (tutti e due i permessi). Sabotaggi: il luogo non tolto (i suoi
// valori restano nella cassaforte, personali); il luogo tolto anche se usato.
TEST(Unione, LuogoDelPuntoToltoNellaCassaforte) {
    namespace pe = kzero::prove::persone;
    InMemoria k033 = pacchetto_k033();   // PP-05: il luogo privato nuovo del punto PU-000001 di PT-000001
    JsonDati mf = JsonDati::parse(k033.file.at("pacchetto.json"));
    mf["impostazioni"]["porta_a_porta_sensibile"] = false;
    k033.file["pacchetto.json"] = mf.dump(2);
    PacchettoInMemoria m;
    m.file = k033.file;
    Parametri t = pe::par("telefonata del 12/9 (prova)", "2026-09-12");
    t.punto = "PU-000001";
    t.togli = true;
    const auto voci_di = [](const Chiuso& z, const std::string& codice) {
        std::set<std::string> out;
        for (const Voce& v : z.voci)
            if (v.file == "luoghi.json" && v.percorso.size() >= 2 && v.percorso[1].at("codice") == codice)
                out.insert((v.campo.empty() ? std::string("(elemento)") : v.campo) + (v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale"));
        return out;
    };
    // 1) Nessuno lo usa.
    {
        InMemoria dopo;
        dopo.file = pe::passo(m, "punto-persona", t).m.file;
        const Chiuso z = chiudi(dopo);
        EXPECT_TRUE(voci_di(z, "PP-05").empty());
        const std::string normale = z.normali.file.at("luoghi.json");
        EXPECT_EQ(normale.find("PP-05"), std::string::npos);
        EXPECT_EQ(normale.find("Tigli"), std::string::npos);
    }
    // 2) Anche il punto di PT-000002 (andata, il mercoledi'): resta legato.
    {
        Parametri p2 = pe::par("telefonata del 12/9 (prova)", "2026-09-12");
        p2.persona = "PT-000002";
        p2.dal = kzero::day_from_text("2026-09-14");
        p2.al = kzero::day_from_text("2027-06-30");
        const PacchettoInMemoria due = pe::passo(m, "punto-persona", p2, {"verso: andata", "luogo: PP-05", "giorni: mercoledi"}).m;
        InMemoria dopo;
        dopo.file = pe::passo(due, "punto-persona", t).m.file;
        const Chiuso z = chiudi(dopo);
        const std::set<std::string> attese = {"civico legato", "comune legato", "nome legato", "via legato"};
        EXPECT_EQ(voci_di(z, "PP-05"), attese);
        EXPECT_EQ(z.normali.file.at("luoghi.json").find("Tigli"), std::string::npos);
    }
}

// K-034 (cambio 10 dell'arbitro e D3): i legami delle schede persona sono dati comuni (codici, date, riferimenti): restano nel file normale, uguali,
// e niente di loro va nella cassaforte. Un luogo privato porta a porta usato da un legame e' legato, anche con "porta_a_porta_sensibile" falso e
// dopo che il punto della persona li' e' stato tolto: il suo indirizzo sta tra i legati, chi apre solo i dati personali non lo riceve. Il caso
// di controllo (lo stesso luogo con l'indirizzo, senza legame ne' punto, porta a porta non sensibile) lo mette tra i personali: la prova
// distingue. Nessun luogo sensibile (il centro diurno della prova lo e': legherebbe gia' le case di chi ci va). Sabotaggi: i luoghi dei legami
// non legati; i legami nella cassaforte.
TEST(Unione, LegamiNellaCassaforte) {
    namespace le = kzero::prove::legami;
    const auto con = [](le::PacchettoInMemoria m, bool porta_a_porta_sensibile) {
        JsonDati pk = JsonDati::parse(m.file.at("pacchetto.json"));
        pk["impostazioni"]["porta_a_porta_sensibile"] = porta_a_porta_sensibile;
        m.file["pacchetto.json"] = pk.dump(2);
        JsonDati l = JsonDati::parse(m.file.at("luoghi.json"));
        for (JsonDati& x : l.at("luoghi")) x.erase("sensibile");
        for (JsonDati& x : l.at("luoghi_privati"))
            if (x.at("codice") == "PAP-343") {
                x["via"] = "Via dei Larici (inventata)";
                x["comune"] = "Pradello";
            }
        m.file["luoghi.json"] = l.dump(2);
        return m;
    };
    const auto par = [](const char* data) { return le::par(data, "telefonata (prova)"); };
    for (const bool porta_a_porta_sensibile : {true, false}) {
        SCOPED_TRACE(porta_a_porta_sensibile ? "porta_a_porta_sensibile vero" : "porta_a_porta_sensibile falso");
        const le::PacchettoInMemoria inizio = con(le::base(), porta_a_porta_sensibile);
        // Il punto del giovedi' di PT-000001 a PAP-343, il legame che lo usa, poi il punto tolto.
        Parametri pp = par("2026-09-12");
        pp.persona = "PT-000001";
        pp.dal = kzero::day_from_text("2026-09-14");
        pp.al = kzero::day_from_text("2027-06-12");
        le::PacchettoInMemoria m = le::passo(inizio, "punto-persona", pp, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"}).m;
        m = le::lega(m, "SP-000001", "2026-09-14",
                     {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi", "regola: SCH-4000933-1 / PAP-343 -> L-CENTRO / giovedi"});
        Parametri t = par("2026-10-06");
        t.punto = "PU-000002";
        t.togli = true;
        m = le::passo(m, "punto-persona", t).m;
        const auto voci_di = [](const Chiuso& z, const std::string& codice) {
            std::set<std::string> out;
            for (const Voce& v : z.voci)
                if (v.file == "luoghi.json" && v.percorso.size() >= 2 && v.percorso[1].at("codice") == codice)
                    out.insert((v.campo.empty() ? std::string("(elemento)") : v.campo) +
                               (v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale"));
            return out;
        };
        InMemoria chiaro;
        chiaro.file = m.file;
        const Chiuso z = chiudi(chiaro);
        EXPECT_EQ(voci_di(z, "PAP-343"), (std::set<std::string>{"comune legato", "via legato"}));
        EXPECT_EQ(z.normali.file.at("luoghi.json").find("Larici"), std::string::npos);
        // I legami: niente nella cassaforte, il file normale li ha tutti, uguali.
        for (const Voce& v : z.voci) EXPECT_FALSE(v.file == "schede_persona.json" && !v.percorso.empty() && v.percorso[0] == "legami");
        EXPECT_EQ(JsonDati::parse(z.normali.file.at("schede_persona.json")).at("legami"), JsonDati::parse(m.file.at("schede_persona.json")).at("legami"));
        // Riaperta: l'indirizzo solo con tutti e due i permessi; i legami uguali per tutti.
        for (const auto& [v, atteso] : std::vector<std::pair<Visibilita, std::string>>{
                 {Visibilita{true, true}, "Via dei Larici (inventata)"}, {Visibilita{true, false}, ""}, {Visibilita{false, true}, ""}}) {
            const ValoriCassaforte x = valori(z, v);
            const Lettura lv = leggi_pacchetto(z.normali, &x);
            ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
            std::string via;
            for (const kzero::Place& l : lv.pacchetto.places)
                if (l.code == "PAP-343") via = l.street;
            EXPECT_EQ(via, atteso);
            ASSERT_EQ(lv.pacchetto.person_links.size(), 1u);
            EXPECT_EQ(lv.pacchetto.person_links[0].history.size(), 1u);
        }
        // Il caso di controllo: lo stesso luogo con l'indirizzo, senza punto ne' legame.
        InMemoria controllo;
        controllo.file = inizio.file;
        EXPECT_EQ(voci_di(chiudi(controllo), "PAP-343"), porta_a_porta_sensibile ? (std::set<std::string>{"comune legato", "via legato"})
                                                                                 : (std::set<std::string>{"comune personale", "via personale"}));
    }
}

// K-040: un luogo privato porta a porta che e' l'arrivo di una scheda utente (PAP-343) e' legato, anche con "porta_a_porta_sensibile" falso e
// senza luoghi sensibili: il suo indirizzo sta tra i legati, chi apre solo i dati personali non lo riceve; quando la versione se ne va
// (sostituita con kzero cambia-scheda-persona dallo stesso giorno) il luogo resta tra i legati per sempre (luoghi_ricordati). L'elenco e'
// comune: resta nel file normale, uguale, e niente di lui va nella cassaforte. Il caso di controllo (lo stesso luogo senza scheda utente) lo
// mette tra i personali: la prova distingue. Sabotaggi: i luoghi delle versioni non legati; i luoghi ricordati non legati; l'elenco nella
// cassaforte.
TEST(Unione, LuoghiDelleSchedeUtenteNellaCassaforte) {
    namespace le = kzero::prove::legami;
    const auto con = [](le::PacchettoInMemoria m, bool porta_a_porta_sensibile) {
        JsonDati pk = JsonDati::parse(m.file.at("pacchetto.json"));
        pk["impostazioni"]["porta_a_porta_sensibile"] = porta_a_porta_sensibile;
        m.file["pacchetto.json"] = pk.dump(2);
        JsonDati l = JsonDati::parse(m.file.at("luoghi.json"));
        l["schema_versione"] = 3;
        for (JsonDati& x : l.at("luoghi")) x.erase("sensibile");
        for (JsonDati& x : l.at("luoghi_privati"))
            if (x.at("codice") == "PAP-343") {
                x.erase("indirizzo");
                x["via"] = "Via dei Larici (inventata)";
                x["comune"] = "Pradello";
            }
        m.file["luoghi.json"] = l.dump(2);
        return m;
    };
    const auto voci_di = [](const Chiuso& z, const std::string& codice) {
        std::set<std::string> out;
        for (const Voce& v : z.voci)
            if (v.file == "luoghi.json" && v.percorso.size() >= 2 && v.percorso[1].at("codice") == codice)
                out.insert((v.campo.empty() ? std::string("(elemento)") : v.campo) +
                           (v.legato ? " legato" : v.classe == Classe::Particolare ? " particolare" : " personale"));
        return out;
    };
    const auto chiudi_m = [](const le::PacchettoInMemoria& m) {
        InMemoria chiaro;
        chiaro.file = m.file;
        return chiudi(chiaro);
    };
    const auto via_di = [](const Chiuso& z, Visibilita v) {
        const ValoriCassaforte x = valori(z, v);
        const Lettura lv = leggi_pacchetto(z.normali, &x);
        EXPECT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
        for (const kzero::Place& l : lv.pacchetto.places)
            if (l.code == "PAP-343") return l.street;
        return std::string("(non c'e')");
    };
    for (const bool porta_a_porta_sensibile : {false, true}) {
        SCOPED_TRACE(porta_a_porta_sensibile ? "porta_a_porta_sensibile vero" : "porta_a_porta_sensibile falso");
        const le::PacchettoInMemoria inizio = con(le::base(), porta_a_porta_sensibile);
        if (!porta_a_porta_sensibile) {   // il caso di controllo: senza scheda utente l'indirizzo e' personale
            const Chiuso z0 = chiudi_m(inizio);
            EXPECT_EQ(voci_di(z0, "PAP-343"), (std::set<std::string>{"comune personale", "via personale"}));
        }
        // Una scheda utente nuova (SP-000010) che arriva a PAP-343.
        const le::PacchettoInMemoria presente =
            le::scheda_nuova(inizio, "", "Neri, Pia (inventato)", "andata", "casa", "PAP-343", "08:00");
        // La versione sostituita dallo stesso giorno (arrivo L-CENTRO): PAP-343 resta tra i luoghi ricordati.
        Parametri pc = le::par();
        pc.scheda = "SP-000010";
        pc.dal = kzero::day_from_text("2026-09-14");
        const le::PacchettoInMemoria andata = le::passo(presente, "cambia-scheda-persona", pc, {"arrivo: L-CENTRO"}).m;
        ASSERT_EQ(JsonDati::parse(andata.file.at("schede_persona.json")).at("luoghi_ricordati"), JsonDati({"PAP-343"}));
        for (const le::PacchettoInMemoria* m : {&presente, &andata}) {
            const Chiuso z = chiudi_m(*m);
            EXPECT_EQ(voci_di(z, "PAP-343"), (std::set<std::string>{"comune legato", "via legato"}));
            EXPECT_EQ(z.normali.file.at("luoghi.json").find("Larici"), std::string::npos);
            // L'elenco: niente nella cassaforte, il file normale lo ha uguale.
            for (const Voce& v : z.voci) EXPECT_FALSE(v.file == "schede_persona.json" && !v.percorso.empty() && v.percorso[0] == "luoghi_ricordati");
            EXPECT_EQ(JsonDati::parse(z.normali.file.at("schede_persona.json")).value("luoghi_ricordati", JsonDati::array()),
                      JsonDati::parse(m->file.at("schede_persona.json")).value("luoghi_ricordati", JsonDati::array()));
            // Riaperta: l'indirizzo solo con tutti e due i permessi.
            EXPECT_EQ(via_di(z, Visibilita{true, true}), "Via dei Larici (inventata)");
            EXPECT_EQ(via_di(z, Visibilita{true, false}), "");
            EXPECT_EQ(via_di(z, Visibilita{false, true}), "");
        }
    }
}

TEST(Unione, ElencoUtentiNellaCassaforte) {
    const InMemoria chiaro = pacchetto_k019();
    const Lettura l = leggi_pacchetto(chiaro);
    ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
    const Chiuso c = chiudi(chiaro);
    std::map<std::string, std::string> trovate;
    for (const Voce& v : c.voci) {
        if (v.file != "elenco_utenti.json") continue;
        // Il percorso: "elenchi", {"chiave": {"committente": ...}}, "utenti", {"codice": ...}, poi i campi (es. "stato").
        ASSERT_GE(v.percorso.size(), 4u) << v.percorso.dump();
        EXPECT_EQ(v.percorso[1].dump(), R"({"chiave":{"committente":"CVA"}})");
        std::string chiave = v.percorso[3].at("codice").get<std::string>() + "/" + v.campo;
        for (std::size_t k = 4; k < v.percorso.size(); ++k) chiave += "@" + v.percorso[k].get<std::string>();
        trovate[chiave] = std::string(v.classe == Classe::Particolare ? "particolare" : "personale") + (v.legato ? " legato" : "");
    }
    const std::map<std::string, std::string> attese = {
        {"U-000001/nome", "personale"},   {"U-000001/casa", "personale"},    {"U-000001/classe", "personale"},
        {"U-000001/sezione", "personale"}, {"U-000002/nome", "personale"},   {"U-000002/casa", "personale"},
        {"U-000002/classe", "personale"}, {"U-000002/sezione", "personale"}, {"U-000002/nota@stato", "personale"},
        {"U-000002/testo@fermata", "personale"}, {"U-000003/nome", "particolare legato"}, {"U-000003/casa", "particolare legato"}};
    EXPECT_EQ(trovate, attese);
    const std::string normale = c.normali.file.at("elenco_utenti.json");
    for (const char* x : {"ZETA", "IOTA", "KAPPA", "Pradello", "segheria", "da attivare", "\"classe\"", "\"sezione\""})
        EXPECT_EQ(normale.find(x), std::string::npos) << x;
    for (const auto& [v, nomi] : std::vector<std::pair<Visibilita, std::string>>{
             {Visibilita{true, true}, "U-000001:ZETA ORSOLA U-000002:IOTA BRUNO U-000003:KAPPA LIDIA "},
             {Visibilita{true, false}, "U-000001:ZETA ORSOLA U-000002:IOTA BRUNO U-000003: "},
             {Visibilita{false, true}, "U-000001: U-000002: U-000003: "}}) {
        const ValoriCassaforte x = valori(c, v);
        const Lettura lv = leggi_pacchetto(c.normali, &x);
        ASSERT_TRUE(lv.forma_valida()) << elenco_problemi(lv.problemi);
        std::string visti;
        for (const kzero::ClientList& e : lv.pacchetto.client_lists)
            for (const kzero::ListUser& u : e.users) visti += u.code + ":" + u.name + " ";
        EXPECT_EQ(visti, nomi);
        // I controlli sull'elenco che usano i nomi (K-CTR-142) per chi ha un permesso solo non sono verificati; gli altri uguali.
        const Resoconto r = controlla_lettura(lv, v);
        const Resoconto tutto = controlla_lettura(l, Visibilita{true, true});
        const auto codici = [](const Resoconto& x) {
            std::vector<std::string> out;
            for (const ProblemaPresentato& p : x.problemi)
                if (p.codice >= "K-CTR-139" && p.codice <= "K-CTR-152") out.push_back(p.codice + " " + p.messaggio);
            return out;
        };
        EXPECT_EQ(codici(r), codici(tutto));
    }
}

// K-020: i valori di prima delle modifiche a mano hanno la classe del loro campo (nome, casa, classe, sezione, nota dello stato e
// testo della fermata personali, nella cassaforte; scuola, stato, tratte e orari di prima comuni, nel file normale). Se la scuola di
// prima e' nel centro diurno, nome e casa (e i valori di prima personali) dell'utente stanno tra i legati, anche se la scuola di
// oggi non lo e'. Sabotaggi: valore di prima personale nel file normale; scuola di prima tolta dal legame.
TEST(Unione, ModificheAManoNellaCassaforte) {
    const InMemoria chiaro = pacchetto_k020();
    const Lettura l = leggi_pacchetto(chiaro);
    ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
    const Chiuso c = chiudi(chiaro);
    std::map<std::string, std::string> trovate;
    for (const Voce& v : c.voci) {
        if (v.file != "elenco_utenti.json") continue;
        const std::string codice = v.percorso[3].at("codice").get<std::string>();
        if (codice != "U-000004" && codice != "U-000005") continue;
        std::string chiave = codice + "/" + v.campo;
        for (std::size_t k = 4; k < v.percorso.size(); ++k) chiave += "@" + v.percorso[k].get<std::string>();
        trovate[chiave] = std::string(v.classe == Classe::Particolare ? "particolare" : "personale") + (v.legato ? " legato" : "");
    }
    const std::map<std::string, std::string> attese = {
        {"U-000004/nome", "personale"},
        {"U-000004/casa", "personale"},
        {"U-000004/classe", "personale"},
        {"U-000004/sezione", "personale"},
        {"U-000004/prima@a_mano@campi@nome", "personale"},
        {"U-000004/prima@a_mano@campi@casa", "personale"},
        {"U-000004/prima@a_mano@campi@classe", "personale"},
        {"U-000004/prima@a_mano@campi@sezione", "personale"},
        {"U-000004/nota@a_mano@campi@stato@prima", "personale"},
        {"U-000004/testo@a_mano@campi@fermata@prima", "personale"},
        {"U-000005/nome", "particolare legato"},
        {"U-000005/casa", "particolare legato"},
        {"U-000005/classe", "particolare legato"},
        {"U-000005/sezione", "particolare legato"}};
    EXPECT_EQ(trovate, attese);
    const std::string normale = c.normali.file.at("elenco_utenti.json");
    for (const char* x : {"LAMDA", "LAMBDA", "via dei Tigli", "da attivare dopo", "Bivio del mulino", "MU NORA", "via del Ponte"})
        EXPECT_EQ(normale.find(x), std::string::npos) << x;
    // I valori di prima comuni restano nel file normale.
    for (const char* x : {"\"SC-CENTRO\"", "\"07:50\"", "\"ORARI MATTINA\""}) EXPECT_NE(normale.find(x), std::string::npos) << x;
    // Chi ha i soli dati personali non legge il nome di U-000005 (legato per la scuola di prima).
    const ValoriCassaforte x = valori(c, Visibilita{true, false});
    const Lettura lb = leggi_pacchetto(c.normali, &x);
    ASSERT_TRUE(lb.forma_valida()) << elenco_problemi(lb.problemi);
    for (const kzero::ClientList& e : lb.pacchetto.client_lists)
        for (const kzero::ListUser& u : e.users) {
            if (u.code == "U-000005") {
                EXPECT_TRUE(u.name.empty());
            }
            if (u.code == "U-000004") {
                EXPECT_EQ(u.name, "LAMBDA NINO");
                ASSERT_NE(u.manual_field(kzero::ListField::Name), nullptr);
                EXPECT_EQ(u.manual_field(kzero::ListField::Name)->before->name, "LAMDA NINO");
            }
        }
}

// K-021 (punto 0, C): anche la fermata di prima (cambiata a mano) in un luogo sensibile lega l'utente, come la scuola di prima: la
// fermata di oggi (F-PRADELLO) non e' sensibile, quella di prima e' il centro diurno (L-CENTRO). Nome e casa stanno tra i legati e
// chi ha i soli dati personali non li legge. Sabotaggio: la fermata di prima tolta dal legame (riservatezza.cpp).
TEST(Unione, FermataDiPrimaInUnLuogoSensibile) {
    InMemoria chiaro = pacchetto_k020();
    JsonDati d = JsonDati::parse(chiaro.file.at("elenco_utenti.json"));
    for (JsonDati& u : d.at("elenchi").at(0).at("utenti"))
        if (u.at("codice") == "U-000001")
            u["a_mano"] = {{"campi", {{"fermata", {{"riferimento", "Mail del committente del 12/11"}, {"data", "2026-11-12"},
                                                   {"prima", {{"luogo", "L-CENTRO"}, {"riconosciuta", "codice_esterno"}}}}}}}};
    chiaro.file["elenco_utenti.json"] = d.dump(2);
    const Lettura l = leggi_pacchetto(chiaro);
    ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
    const kzero::Index idx(l.pacchetto);
    EXPECT_TRUE(LegameSensibile(&idx).utente("U-000001"));
    const Chiuso c = chiudi(chiaro);
    std::map<std::string, std::string> trovate;
    for (const Voce& v : c.voci)
        if (v.file == "elenco_utenti.json" && v.percorso[3].at("codice") == "U-000001" && v.percorso.size() == 4)
            trovate[v.campo] = std::string(v.classe == Classe::Particolare ? "particolare" : "personale") + (v.legato ? " legato" : "");
    const std::map<std::string, std::string> attese = {
        {"nome", "particolare legato"}, {"casa", "particolare legato"}, {"classe", "particolare legato"}, {"sezione", "particolare legato"}};
    EXPECT_EQ(trovate, attese);
    const ValoriCassaforte x = valori(c, Visibilita{true, false});
    const Lettura lb = leggi_pacchetto(c.normali, &x);
    ASSERT_TRUE(lb.forma_valida()) << elenco_problemi(lb.problemi);
    for (const kzero::ClientList& e : lb.pacchetto.client_lists)
        for (const kzero::ListUser& u : e.users)
            if (u.code == "U-000001") {
                EXPECT_TRUE(u.name.empty());
            }
}

// K-011 aggiunta 2: la dichiarazione del modo delle corse e' un dato particolare; motivo e chi, personali dentro un dato
// particolare, stanno tra i legati (tutti e due i permessi). La forzatura resta comune: motivo e chi solo personali.
TEST(Unione, DichiarazioneParticolareConMotivoLegato) {
    const std::string prove = KZERO_CARTELLA_PROVE;
    const Chiuso c = chiudi(da_cartella(prove + "/esempi/k011-orari"));
    std::map<std::string, std::string> trovate;   // "<cosa>/<campo>" -> classe e legato
    for (const Voce& v : c.voci) {
        if (v.file != "aziende.json") continue;
        std::string cosa;
        for (const JsonDati& p : v.percorso)
            if (p.is_string() && (p == "dichiarazione" || p == "forzatura")) cosa = p.get<std::string>();
        if (cosa.empty()) continue;
        const std::string chiave = cosa + "/" + v.campo;
        const std::string valore = std::string(v.classe == Classe::Particolare ? "particolare" : "personale") + (v.legato ? " legato" : "");
        EXPECT_TRUE(!trovate.count(chiave) || trovate[chiave] == valore) << chiave;
        trovate[chiave] = valore;
    }
    EXPECT_EQ(trovate["dichiarazione/motivo"], "particolare legato");
    EXPECT_EQ(trovate["dichiarazione/chi"], "particolare legato");
    EXPECT_EQ(trovate["dichiarazione/quando"], "particolare");
    EXPECT_EQ(trovate["forzatura/motivo"], "personale");
    EXPECT_EQ(trovate["forzatura/chi"], "personale");
    EXPECT_FALSE(trovate.count("forzatura/quando"));   // comune: resta nel file normale
    // Chi ha solo i dati particolari riceve la dichiarazione senza motivo e chi; chi ha solo i personali non la riceve.
    for (const Visibilita v : {Visibilita{false, true}, Visibilita{true, false}}) {
        const ValoriCassaforte x = valori(c, v);
        const Lettura l = leggi_pacchetto(c.normali, &x);
        ASSERT_TRUE(l.forma_valida()) << elenco_problemi(l.problemi);
        const kzero::CompanySettings* alfa = nullptr;
        for (const kzero::CompanySettings& a : l.pacchetto.company_settings)
            if (a.company.code == "ALFA") alfa = &a;
        ASSERT_TRUE(alfa && alfa->trip_modes);
        std::size_t dichiarazioni = 0;
        for (const auto* elenco_voci : {&alfa->trip_modes->by_service, &alfa->trip_modes->by_trip})
            for (const kzero::ModeEntry& e : *elenco_voci)
                if (e.declaration) {
                    ++dichiarazioni;
                    EXPECT_TRUE(e.declaration->reason.empty() && e.declaration->who.empty());
                }
        EXPECT_EQ(dichiarazioni, v.particolari ? 2u : 0u);
    }
}

// K-012: nel pacchetto di prova dei servizi la gita scolastica (studenti delle medie, servizio NCC) ha la categoria NCC, non
// scolastico; l'auto e il pullman del noleggio NCC; la navetta degli operai (servizio "altro") altro.
TEST(Unione, CategorieDelPacchettoDeiServizi) {
    const std::string prove = KZERO_CARTELLA_PROVE;
    const Lettura l = leggi_pacchetto(da_cartella(prove + "/esempi/k012-servizi"));
    ASSERT_TRUE(l.forma_valida());
    const kzero::Index idx(l.pacchetto);
    const auto categoria = [&](const char* corsa) { return idx.category(*idx.trip(corsa)).value(); };
    for (const char* c : {"C-GITA-SCUOLA-A", "C-GITA-SCUOLA-R", "C-NCC-AUTO-A", "C-NCC-BUS-1", "C-GITA-A"})
        EXPECT_EQ(categoria(c), kzero::ServiceType::Ncc) << c;
    EXPECT_EQ(categoria("C-NAVETTA-1"), kzero::ServiceType::Other);
    EXPECT_EQ(categoria("C-RM-1"), kzero::ServiceType::Mixed);
}

// K-012: i servizi occasionali del Reg. 561 nelle norme. Versione 3 (il demo): l'NCC certo, "altro" da confermare. Versione 2
// (il pacchetto di prova del K-011, che resta alla versione 2): un solo "da confermare" per tutto l'elenco, letto tipo per tipo
// come allora: "altro" da confermare, nessun NCC (mai trasformato da solo).
TEST(Unione, ServiziOccasionaliNelleVersioni) {
    const std::string prove = KZERO_CARTELLA_PROVE;
    const auto occasionali = [&](const std::string& cartella) {
        const Lettura l = leggi_pacchetto(da_cartella(prove + cartella));
        EXPECT_TRUE(l.forma_valida()) << cartella;
        for (const kzero::Norms& n : l.pacchetto.norms)
            for (const kzero::Regime& r : n.regimes)
                if (r.code == "R-561") return std::make_pair(l.versioni.at("norme.json"), r.occasional);
        return std::make_pair(0, kzero::Applies<kzero::ServiceKind>{});
    };
    const auto [v4, demo] = occasionali("/../esempi/demo");
    EXPECT_EQ(v4, 4);   // K-018: le parole sulla salute; i servizi occasionali come nella versione 3
    EXPECT_TRUE(demo.present);
    EXPECT_EQ(demo.certain, std::vector<kzero::ServiceKind>{kzero::ServiceKind::Ncc});
    EXPECT_EQ(demo.to_confirm, std::vector<kzero::ServiceKind>{kzero::ServiceKind::Other});
    const auto [v2, k011] = occasionali("/esempi/k011-orari");
    EXPECT_EQ(v2, 2);
    EXPECT_TRUE(k011.present);
    EXPECT_TRUE(k011.certain.empty());
    EXPECT_EQ(k011.to_confirm, std::vector<kzero::ServiceKind>{kzero::ServiceKind::Other});
}

// K-013 (controllo del K-012): nelle norme versione 2 "da_confermare" dei servizi occasionali e' facoltativo. Senza, oppure
// false, i tipi dell'elenco sono servizi occasionali certi (mai da confermare per un valore che manca).
TEST(Unione, ServiziOccasionaliVersione2Certi) {
    const std::string prove = KZERO_CARTELLA_PROVE;
    const std::string scritto = "\"servizi_occasionali\": { \"tipi_servizio\": [\"altro\"], \"da_confermare\": true }";
    for (const std::string nuovo : {"\"servizi_occasionali\": { \"tipi_servizio\": [\"altro\"] }",
                                    "\"servizi_occasionali\": { \"tipi_servizio\": [\"altro\"], \"da_confermare\": false }"}) {
        InMemoria m = da_cartella(prove + "/esempi/k011-orari");
        std::string& norme = m.file.at("norme.json");
        const std::size_t pos = norme.find(scritto);
        ASSERT_NE(pos, std::string::npos);
        norme.replace(pos, scritto.size(), nuovo);
        const Lettura l = leggi_pacchetto(m);
        ASSERT_TRUE(l.forma_valida()) << nuovo;
        EXPECT_EQ(l.versioni.at("norme.json"), 2);
        bool trovato = false;
        for (const kzero::Norms& n : l.pacchetto.norms)
            for (const kzero::Regime& r : n.regimes)
                if (r.code == "R-561") {
                    trovato = true;
                    EXPECT_TRUE(r.occasional.present) << nuovo;
                    EXPECT_EQ(r.occasional.certain, std::vector<kzero::ServiceKind>{kzero::ServiceKind::Other}) << nuovo;
                    EXPECT_TRUE(r.occasional.to_confirm.empty()) << nuovo;
                }
        EXPECT_TRUE(trovato);
    }
}

TEST(Unione, OgniCampoRiservatoDegliSchemiCompareNeiPacchettiDelleProve) {
    // I campi riservati di una versione dello schema.
    const auto riservati_di = [](const std::string& schema, int versione) {
        std::set<std::string> r;
        const JsonDati* radice = SchemiDati::incorporati().schema(schema, versione);
        if (radice) campi_riservati(*radice, *radice, "", r, 0);
        return r;
    };
    std::map<std::string, std::set<std::string>> usati;   // schema -> percorsi usati nei file dell'ultima versione
    std::vector<PacchettoDiProva> pacchetti = pacchetti_delle_prove();
    pacchetti.push_back({"k019-elenco", pacchetto_k019()});   // K-019: profili ed elenco utenti
    pacchetti.push_back({"k020-elenco", pacchetto_k020()});   // K-020: elenco della versione 2, con le modifiche a mano
    {
        // K-027: lo stesso elenco del K-020 alla versione 3 (la 3 contiene la 2): cosi' le modifiche a mano contano anche per l'ultima versione.
        InMemoria v3 = pacchetto_k020();
        JsonDati e = JsonDati::parse(v3.file.at("elenco_utenti.json"));
        e["schema_versione"] = 3;
        v3.file["elenco_utenti.json"] = e.dump(2);
        pacchetti.push_back({"k020-elenco-v3", v3});
    }
    {
        InMemoria k021;   // K-021: servizi della versione 4 (individualizzato) e il registro delle schede (le due caselle)
        k021.file = kzero::prove::schede::pacchetto_con_schede().file;
        // Un servizio "altro" della versione 4, con la sua descrizione (dato particolare).
        JsonDati sv = JsonDati::parse(k021.file.at("servizi.json"));
        for (JsonDati& x : sv.at("servizi"))
            if (x.at("codice") == "S-4000124-1") {
                x["tipo"] = "altro";
                x["tipo_descrizione"] = "navetta di prova";
            }
        k021.file["servizi.json"] = sv.dump(2);
        pacchetti.push_back({"k021-schede", k021});
    }
    {
        // K-024: il profilo e il registro alla versione 3 (tipo del profilo e delle regole, tipo scelto e numero dei disabili nella copia
        // della scheda), con le descrizioni per "altro".
        namespace sc = kzero::prove::schede;
        InMemoria k024;
        k024.file = sc::con_schede(sc::pacchetto_k024(), sc::fogli_k024()).file;
        JsonDati pr = JsonDati::parse(k024.file.at("profili_schede.json"));
        JsonDati& p0 = pr.at("profili").at(0);
        p0.at("servizio")["tipo"] = "altro";
        p0.at("servizio")["tipo_descrizione"] = "servizio di prova";
        p0.at("servizio")["tipo_gruppo"] = "altro";
        p0.at("servizio")["tipo_gruppo_descrizione"] = "gruppo di prova";
        p0.at("regole_tipo").at(0).at("servizio")["tipo_descrizione"] = "regola di prova";
        p0.at("regole_tipo").at(0).at("servizio")["tipo_gruppo_descrizione"] = "gruppo della regola di prova";
        k024.file["profili_schede.json"] = pr.dump(2);
        JsonDati rg = JsonDati::parse(k024.file.at("schede_servizi.json"));
        bool con_regola = false;
        for (JsonDati& s : rg.at("schede"))
            for (JsonDati& v : s.at("versioni")) {
                JsonDati& tipo = v.at("scheda").at("tipo");
                tipo["tipo_descrizione"] = "descrizione di prova";
                tipo["tipo_gruppo_descrizione"] = "gruppo di prova";
                con_regola = con_regola || tipo.contains("regola");
            }
        EXPECT_TRUE(con_regola);
        k024.file["schede_servizi.json"] = rg.dump(2);
        pacchetti.push_back({"k024-schede", k024});
    }
    {
        // K-027: l'elenco alla versione 3 con i punti, uno sblocco a voce (chi l'ha detto, personale) e un periodo "non frequenta" con la
        // nota (personale).
        namespace pu = kzero::prove::punti;
        InMemoria k027;
        k027.file = pu::con_elenco(pu::pacchetto_k027(), [](kzero::ClientList& l, const kzero::Package& p) {
                        kzero::ListUser& v = pu::utente(l, "VERDI LUCA");
                        kzero::ListUserUnlock s("AM", "telefonata all'ufficio trasporti", *kzero::day_from_text("2026-11-03"), {});
                        s.by_voice = true;
                        s.who = "ufficio trasporti";
                        v.unlocks.push_back(s);
                        pu::punto(v, "AM", "2026-09-14", {pu::regola(p, "SCH-4000903-1", "F-CASTELROVO")});
                        kzero::NotAttending n;
                        n.from = *kzero::day_from_text("2026-11-02");
                        n.note = "nota di prova";
                        n.mark = kzero::ManualMark{"telefonata", *kzero::day_from_text("2026-10-30")};
                        pu::utente(l, "NERI MARCO").not_attending.push_back(n);
                    }).file;
        pacchetti.push_back({"k027-punti", k027});
    }
    {
        // K-029: le schede della ditta, con "a chi" (personale) e il tipo, le caselle e i disabili della scheda (particolari).
        namespace di = kzero::prove::ditta;
        InMemoria k029;
        Parametri p = di::par("prova", "2026-11-20");
        p.scheda = "SD-000001";
        di::PacchettoInMemoria m = di::con_la_copia(di::base(), true);
        m = di::passo(m, "cambia-scheda-ditta", p, {"individualizzato: no", "attrezzato: no", "disabili: 0", "tipo: altro: navetta di prova / altro: gruppo di prova"}).m;
        m = di::stato(m, "SD-000001", "mandata", "2026-11-21", std::nullopt, {"come: mail", "a chi: ufficio di prova"});
        k029.file = m.file;
        pacchetti.push_back({"k029-ditta", k029});
    }
    {
        // K-031: le schede persona lette dal file (nomi, case, il testo e l'indirizzo di una partenza e di un arrivo non riconosciuti,
        // attrezzato, accompagnatore e di chi) con il tipo "altro" del profilo (descrizioni comprese) e due eccezioni alla consegna (a casa
        // e in un luogo, con chi l'ha autorizzata).
        namespace pe = kzero::prove::persone;
        pe::PacchettoInMemoria m = pe::base();
        JsonDati pr = JsonDati::parse(m.file.at("profili_schede_persona.json"));
        pr.at("profili").at(0)["tipo"] = JsonDati{{"tipo", "altro"}, {"tipo_descrizione", "servizio di prova"}, {"tipo_gruppo", "altro"},
                                                  {"tipo_gruppo_descrizione", "gruppo di prova"}};
        m.file["profili_schede_persona.json"] = pr.dump(2);
        pe::Righe righe = pe::righe_k031();
        righe.at(5).at(9) = "Biblioteca di prova";   // 1004, ritorno: la partenza non si riconosce
        righe.at(5).at(11) = "Via di prova 1";
        m = pe::leggi(m, pe::file_k031(righe), "2026-09-10", [](Parametri& p) {
                p.validita_schede = "1005=presa-in-carico";
                p.stessa_persona = "1002=1001";
            }).m;
        Parametri c = pe::par("autorizzazione di prova", "2026-09-12");
        c.persona = "PT-000001";
        c.dal = kzero::day_from_text("2026-09-14");
        c.al = kzero::day_from_text("2026-12-22");
        m = pe::passo(m, "consegna-persona", c, {"verso: ritorno", "luogo: casa", "documento: modulo di prova", "autorizzata da: genitore di prova"}).m;
        c.persona = "PT-000003";
        m = pe::passo(m, "consegna-persona", c, {"verso: andata", "luogo: L-SOSTA-VALFONDA", "documento: modulo di prova 2",
                                                 "autorizzata da: tutore di prova"}).m;
        InMemoria k031;
        k031.file = m.file;
        pacchetti.push_back({"k031-persone", k031});
    }
    {
        // K-032: il pacchetto delle finestre dei centri con una deroga (tutta particolare, chi l'ha autorizzata legata).
        namespace pe = kzero::prove::persone;
        namespace fi = kzero::prove::finestre;
        Parametri c = pe::par("telefonata (prova)", "2026-09-12");
        c.scheda = "SP-000001";
        c.dal = kzero::day_from_text("2026-09-14");
        c.al = kzero::day_from_text("2026-12-21");
        InMemoria k032;
        k032.file = pe::passo(fi::letto(), "deroga-persona", c, {"giorni: lunedi", "dalle: 09:30", "alle: 09:45", "motivo: motivo di prova",
                                                                 "autorizzata da: responsabile di prova"}).m.file;
        pacchetti.push_back({"k032-finestre", k032});
    }
    {
        // K-033: i luoghi del pacchetto dei servizi alla versione 3 (la 3 contiene la 2 con le stesse classi: aggiunge via, civico, frazione e
        // cap), cosi' i campi dei luoghi privati di prima contano anche per l'ultima versione; poi il pacchetto con la casa e il punto.
        bool trovato = false;
        for (const PacchettoDiProva& p : pacchetti_delle_prove())
            if (p.nome == "/esempi/k012-servizi") {
                InMemoria v3 = p.chiaro;
                JsonDati l = JsonDati::parse(v3.file.at("luoghi.json"));
                ASSERT_EQ(l.at("schema_versione"), 2);
                l["schema_versione"] = 3;
                v3.file["luoghi.json"] = l.dump(2);
                pacchetti.push_back({"k012-servizi-luoghi-v3", v3});
                // K-044: la versione 4 aggiunge solo campi comuni (i limiti dei luoghi privati, senza note): le classi sono le stesse della 3.
                EXPECT_EQ(riservati_di("luoghi", 4), riservati_di("luoghi", 3));
                trovato = true;
            }
        EXPECT_TRUE(trovato);
        pacchetti.push_back({"k033-casa", pacchetto_k033()});
    }
    {
        // K-037: il pacchetto del K-035 con l'orario della ditta confermato e un visto sull'ora (il motivo, particolare).
        namespace le = kzero::prove::legami;
        namespace fs35 = kzero::prove::finestre_scheda;
        Parametri c = le::par();
        c.scheda = "SP-000010";
        c.dal = kzero::day_from_text("2026-09-14");
        le::PacchettoInMemoria m = le::passo(fs35::legato(), "orario-persona", c, {"tutti: confermato"}).m;
        c.giorno = "lunedi";
        InMemoria k037;
        k037.file = le::passo(m, "orario-visto", c, {"motivo: motivo di prova"}).m.file;
        pacchetti.push_back({"k037-visto", k037});
    }
    {
        // K-047: gli stessi turni alla versione 2 (le competenze nella versione del turno).
        for (const PacchettoDiProva& p : pacchetti_delle_prove())
            if (p.nome == "/esempi/k012-servizi") {
                InMemoria v2 = p.chiaro;
                v2.file["turni.json"] = kzero::api::turni::documento(leggi_pacchetto(v2).pacchetto).dump(2);
                pacchetti.push_back({"k012-servizi-turni-v2", v2});
            }
    }
    for (const PacchettoDiProva& p : pacchetti)
        for (const auto& [file, testo] : p.chiaro.file) {
            const FileDati* f = file_dati_per_nome(file);
            if (!f || file == "pacchetto.json") continue;
            const JsonDati d = JsonDati::parse(testo);
            // Conta anche un file di una versione precedente con gli stessi campi riservati dell'ultima (es. aziende 3 e 4 del
            // K-018, che aggiunge solo un campo comune).
            const int v = d.value("schema_versione", 0);
            if (v != f->versioni.back() && riservati_di(f->schema, v) != riservati_di(f->schema, f->versioni.back())) continue;
            percorsi_usati(d, "", usati[f->schema]);
        }
    std::string mancanti;
    for (const FileDati& f : file_dati()) {
        if (f.file == "pacchetto.json") continue;
        const JsonDati* radice = SchemiDati::incorporati().schema(f.schema, f.versioni.back());
        ASSERT_NE(radice, nullptr) << f.schema;
        std::set<std::string> riservati;
        campi_riservati(*radice, *radice, "", riservati, 0);
        for (const std::string& c : riservati)
            if (!usati[f.schema].count(c)) mancanti += f.file + " " + c + "\n";
    }
    EXPECT_TRUE(mancanti.empty()) << "Campi personali o particolari degli schemi che nessun pacchetto delle prove usa (vanno "
                                     "aggiunti al pacchetto di prova dei servizi, tests/strumenti/genera_k012.py):\n"
                                  << mancanti;
}

TEST(Unione, ComandiConPermessiParziali) {
    const DefinizioneComando* controlla = trova_comando("controlla");
    const DefinizioneComando* giornata = trova_comando("giornata");
    const DefinizioneComando* ore = trova_comando("ore");
    ASSERT_TRUE(controlla && giornata && ore);
    std::string errori;
    for (const PacchettoDiProva& p : pacchetti_delle_prove()) {
        // I giorni della giornata: pochi, scelti perche' ogni corsa fatta da una persona compaia almeno una volta.
        const Lettura completa = leggi_pacchetto(p.chiaro);
        ASSERT_TRUE(completa.forma_valida()) << p.nome << "\n" << elenco_problemi(completa.problemi);
        const kzero::DateRange periodo = completa.pacchetto.manifest.period;
        kzero::HoursRequest richiesta;
        richiesta.report = true;
        richiesta.from = periodo.from;
        richiesta.to = periodo.to;
        kzero::HoursReport orari;
        const Resoconto r = controlla_lettura(leggi_pacchetto(p.chiaro), Visibilita{true, true}, &richiesta, &orari);
        std::map<kzero::Day, std::set<std::string>> corse_del_giorno;
        for (const kzero::PersonHours& ph : orari.persons)
            for (const kzero::DayHours& dh : ph.days)
                for (const kzero::TripOnDay& t : dh.trips) corse_del_giorno[dh.pd->day].insert(t.trip->code);
        std::set<std::string> da_coprire;
        for (const auto& [d, c] : corse_del_giorno) da_coprire.insert(c.begin(), c.end());
        std::vector<kzero::Day> giorni = {periodo.from};
        while (!da_coprire.empty()) {
            kzero::Day migliore = 0;
            std::size_t quante = 0;
            for (const auto& [d, c] : corse_del_giorno) {
                const std::size_t n = static_cast<std::size_t>(std::count_if(c.begin(), c.end(), [&](const std::string& x) { return da_coprire.count(x) > 0; }));
                if (n > quante) {
                    quante = n;
                    migliore = d;
                }
            }
            if (quante == 0) break;
            giorni.push_back(migliore);
            for (const std::string& x : corse_del_giorno.at(migliore)) da_coprire.erase(x);
        }
        const Chiuso c = chiudi(p.chiaro);
        for (const Visibilita v : {Visibilita{true, false}, Visibilita{false, true}, Visibilita{true, true}}) {
            const ValoriCassaforte valori_utente = valori(c, v);
            const auto lettura = [&] {
                accesso::LetturaPerComando lc;
                lc.lettura = leggi_pacchetto(c.normali, &valori_utente);
                lc.visibilita = v;
                lc.utente = "PROVA";
                lc.permessi = cassaforte::Permessi{v.personali, v.particolari};
                return lc;
            };
            const std::string chi = p.nome + (v.personali && v.particolari ? " (tutti i permessi)" : v.personali ? " (solo personali)" : " (solo particolari)");
            for (const Formato formato : {Formato::Testo, Formato::Json}) {
                Parametri par;
                par.formato = formato;
                par.includi_dati_personali = v.personali;
                par.includi_dati_particolari = v.particolari;
                par.utente = "PROVA";
                par.argomenti = {"pacchetto in memoria"};
                const std::string f = formato == Formato::Json ? " json" : "";
                senza_errore_interno([&] { return controlla_su(*controlla, par, lettura()); }, chi + ": controlla" + f, errori);
                Parametri po = par;
                po.dal = periodo.from;
                po.al = periodo.to;
                senza_errore_interno([&] { return ore_su(*ore, po, lettura()); }, chi + ": ore di tutto il periodo" + f, errori);
                for (const kzero::Day d : giorni) {
                    Parametri pg = par;
                    pg.data = d;
                    senza_errore_interno([&] { return giornata_su(*giornata, pg, lettura()); },
                                         chi + ": giornata del " + kzero::text_from_day(d) + f, errori);
                }
            }
        }
    }
    EXPECT_TRUE(errori.empty()) << errori;
}

// --- K-013: orari senza i dati particolari, prova per differenza -----------------------------------------------------------

namespace {

// Il pacchetto di prova dei servizi (k012-servizi) con il tipo di un servizio cambiato. Uguale in tutte le coppie: il servizio
// ha una descrizione del tipo (obbligatoria per "altro", ammessa per gli altri) e i mezzi delle corse provate hanno tutti e due
// gli usi (un'autorizzazione senza fine per l'uso che non hanno), cosi' nessun tipo fa nascere un errore nei dati.
InMemoria con_il_tipo(const std::string& servizio, const std::string& tipo) {
    InMemoria m = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/esempi/k012-servizi");
    JsonDati s = JsonDati::parse(m.file.at("servizi.json"));
    bool trovato = false;
    for (JsonDati& x : s.at("servizi"))
        if (x.at("codice") == servizio) {
            x["tipo"] = tipo;
            x["tipo_descrizione"] = "Servizio della prova per differenza";
            trovato = true;
        }
    EXPECT_TRUE(trovato) << servizio;
    m.file["servizi.json"] = s.dump(2);
    JsonDati v = JsonDati::parse(m.file.at("mezzi.json"));
    const std::map<std::string, std::string> uso_in_piu = {{"V-NCC-50", "LINEA"}, {"V-17", "NCC"}, {"ALFA-03", "LINEA"}, {"V-NCC-8", "LINEA"}};
    for (JsonDati& x : v.at("mezzi")) {
        const auto it = uso_in_piu.find(x.at("codice").get<std::string>());
        if (it == uso_in_piu.end()) continue;
        x["autorizzazioni_uso"].push_back({{"uso", it->second},
                                           {"ente", "Ente di prova (inventato)"},
                                           {"riferimento", "Distrazione di prova (inventata)"},
                                           {"dal", "2026-01-01"},
                                           {"al", "2099-12-31"}});
    }
    m.file["mezzi.json"] = v.dump(2);
    return m;
}

// Toglie dall'uscita i totali dell'intero pacchetto (errori e avvisi, anche quelli che si contano soltanto): l'unica
// differenza ammessa tra le due uscite.
std::string senza_totali(const std::string& uscita, Formato formato) {
    if (formato == Formato::Json) {
        JsonDati j = JsonDati::parse(uscita);
        for (const char* k : {"riepilogo", "problemi_riservati", "controllo"}) j.erase(k);
        return j.dump(1);
    }
    std::istringstream in(uscita);
    std::string out;
    for (std::string r; std::getline(in, r);) {
        if (r.rfind("Riepilogo:", 0) == 0 || r.rfind("Problemi sui dati particolari (salute), non elencati", 0) == 0 ||
            r.rfind("Controllo del pacchetto:", 0) == 0)
            continue;
        out += r + "\n";
    }
    return out;
}

// L'esito delle leggi in un'uscita JSON di kzero ore (con tutti i dati): per ogni persona e giornata i regimi con le loro
// famiglie, e i problemi della persona.
std::string esito_delle_leggi(const std::string& uscita) {
    const JsonDati j = JsonDati::parse(uscita);
    std::string out;
    for (const JsonDati& p : j.at("persone")) {
        for (const JsonDati& g : p.at("giornate")) {
            if (!g.at("regimi").is_array()) continue;
            for (const JsonDati& r : g.at("regimi"))
                out += p.at("codice").get<std::string>() + " " + g.at("data").get<std::string>() + " " + r.at("codice").dump() +
                       (r.at("per_scelta").get<bool>() ? " per scelta " : " ") + r.at("famiglie").dump() + "\n";
        }
        if (p.at("problemi").is_array())
            for (const JsonDati& q : p.at("problemi")) out += p.at("codice").get<std::string>() + " " + q.dump() + "\n";
    }
    return out;
}

// La prima riga diversa, per il messaggio della prova.
std::string prima_differenza(const std::string& a, const std::string& b) {
    std::istringstream x(a), y(b);
    std::string ra, rb;
    for (int n = 1;; ++n) {
        const bool ha = static_cast<bool>(std::getline(x, ra)), hb = static_cast<bool>(std::getline(y, rb));
        if (!ha && !hb) return "";
        if (!ha || !hb || ra != rb) return "riga " + std::to_string(n) + ":\n    " + (ha ? ra : "(fine)") + "\n    " + (hb ? rb : "(fine)");
    }
}

}  // namespace

// Criterio di accettazione del K-013 (arbitro): per ogni coppia di tipi di servizio, due pacchetti uguali tranne il tipo
// dichiarato di un servizio, tutti e due senza errori nei dati. Senza i dati particolari (di base, e con i soli dati personali)
// kzero controlla, kzero ore (tutto il periodo) e kzero giornata (i giorni delle corse del servizio), in testo e JSON, danno
// la stessa uscita, tranne i totali dell'intero pacchetto: ogni altra differenza e' una fuga del tipo di servizio. I servizi
// sono scelti dove il tipo cambia l'esito delle leggi (lo controlla la prova con i dati particolari): l'escursione NCC con il
// pullman (corse di 140, 25 e 100 km: linea, scolastico e disabili oltre i 50 km, NCC occasionale certo, altro da confermare,
// L. 138 certa, da confermare o no), il servizio per disabili del centro diurno (corse fino a 50 km con il minibus da 13 persone
// e con il mezzo da 18: escluso dal 561 con certezza come scolastico o linea, da confermare come disabili, mai come NCC) e il
// noleggio con l'auto da 9 persone (fuori dal 561: come NCC nessuna legge sugli orari vale, come linea vale la L. 138).
TEST(Unione, OrariSenzaDatiParticolariProvaPerDifferenza) {
    const DefinizioneComando* controlla = trova_comando("controlla");
    const DefinizioneComando* giornata = trova_comando("giornata");
    const DefinizioneComando* ore = trova_comando("ore");
    ASSERT_TRUE(controlla && giornata && ore);
    const std::vector<std::string> tipi = {"linea", "scolastico", "disabili", "ncc", "altro"};
    std::string fughe;
    std::map<std::string, int> con_effetto;   // coppia di tipi -> in quanti servizi il tipo cambia l'esito delle leggi
    int coppie = 0;
    for (const std::string servizio : {"S-NCC-BUS", "S-DIS", "S-NCC-AUTO"}) {
        // I giorni delle corse del servizio fatte da una persona (con tutti i dati, dal pacchetto del primo tipo).
        std::vector<kzero::Day> giorni;
        {
            const Lettura l = leggi_pacchetto(con_il_tipo(servizio, tipi.front()));
            ASSERT_TRUE(l.forma_valida()) << servizio;
            std::set<std::string> corse;
            for (const kzero::Trip& t : l.pacchetto.trips)
                for (const kzero::Ref& s : t.services)
                    if (s.code == servizio) corse.insert(t.code);
            kzero::HoursRequest richiesta;
            richiesta.report = true;
            richiesta.from = l.pacchetto.manifest.period.from;
            richiesta.to = l.pacchetto.manifest.period.to;
            kzero::HoursReport orari;
            // Il resoconto resta vivo: le corse del resoconto degli orari puntano al suo pacchetto.
            const Resoconto r = controlla_lettura(leggi_pacchetto(con_il_tipo(servizio, tipi.front())), Visibilita{true, true}, &richiesta, &orari);
            std::set<kzero::Day> visti;
            for (const kzero::PersonHours& ph : orari.persons)
                for (const kzero::DayHours& dh : ph.days)
                    for (const kzero::TripOnDay& t : dh.trips)
                        if (corse.count(t.trip->code)) visti.insert(dh.pd->day);
            ASSERT_FALSE(visti.empty()) << servizio;
            giorni.assign(visti.begin(), visti.end());
            if (giorni.size() > 2) giorni.erase(giorni.begin() + 1, giorni.end() - 1);   // il primo e l'ultimo
        }
        for (std::size_t i = 0; i < tipi.size(); ++i)
            for (std::size_t k = i + 1; k < tipi.size(); ++k) {
                ++coppie;
                const std::string tipi_coppia = tipi[i] + " <-> " + tipi[k];
                const std::string coppia = servizio + " " + tipi_coppia;
                con_effetto[tipi_coppia] += 0;
                const InMemoria a = con_il_tipo(servizio, tipi[i]), b = con_il_tipo(servizio, tipi[k]);
                for (const InMemoria* m : {&a, &b}) {
                    const Resoconto r = controlla_lettura(leggi_pacchetto(*m), Visibilita{true, true});
                    ASSERT_TRUE(r.lettura.forma_valida()) << coppia;
                    ASSERT_EQ(r.errori_nei_dati(), 0) << coppia << ": la coppia si deve poter fare senza errori nei dati";
                }
                const auto esegui = [&](const InMemoria& m, const DefinizioneComando& c, Parametri par) {
                    accesso::LetturaPerComando lc;
                    lc.lettura = leggi_pacchetto(m);
                    lc.visibilita = Visibilita{par.includi_dati_personali, par.includi_dati_particolari};
                    par.argomenti = {"pacchetto in memoria"};
                    if (&c == controlla) return controlla_su(c, par, std::move(lc)).uscita;
                    if (&c == ore) return ore_su(c, par, std::move(lc)).uscita;
                    return giornata_su(c, par, std::move(lc)).uscita;
                };
                // Con i dati particolari il tipo cambia l'esito delle leggi (altrimenti la coppia non proverebbe niente).
                {
                    Parametri par;
                    par.formato = Formato::Json;
                    par.includi_dati_personali = par.includi_dati_particolari = true;
                    par.dal = giorni.front() - 6;
                    par.al = giorni.back() + 6;
                    if (esito_delle_leggi(esegui(a, *ore, par)) != esito_delle_leggi(esegui(b, *ore, par))) ++con_effetto[tipi_coppia];
                }
                for (const bool personali : {false, true})
                    for (const Formato formato : {Formato::Testo, Formato::Json}) {
                        Parametri par;
                        par.formato = formato;
                        par.includi_dati_personali = personali;
                        std::vector<std::pair<std::string, Parametri>> comandi;
                        comandi.push_back({"controlla", par});
                        Parametri po = par;
                        po.dal = kzero::day_from_ymd(2026, 9, 1);
                        po.al = kzero::day_from_ymd(2027, 8, 31);
                        comandi.push_back({"ore di tutto il periodo", po});
                        for (const kzero::Day d : giorni) {
                            Parametri pg = par;
                            pg.data = d;
                            comandi.push_back({"giornata del " + kzero::text_from_day(d), pg});
                        }
                        for (const auto& [nome, p] : comandi) {
                            const DefinizioneComando& c = nome == "controlla" ? *controlla : nome.rfind("ore", 0) == 0 ? *ore : *giornata;
                            const std::string x = senza_totali(esegui(a, c, p), formato), y = senza_totali(esegui(b, c, p), formato);
                            if (x != y)
                                fughe += "\n  " + coppia + ", " + nome + (personali ? ", --includi-dati-personali" : "") +
                                         (formato == Formato::Json ? ", json" : ", testo") + ": " + prima_differenza(x, y);
                        }
                    }
            }
    }
    EXPECT_EQ(coppie, 30);
    // Ogni coppia di tipi cambia l'esito delle leggi in almeno uno dei servizi (nel servizio per disabili NCC e "altro" danno
    // lo stesso esito: la differenza, il 15 + 15, si vede nell'escursione con il pullman).
    std::string senza_effetto;
    for (const auto& [c, n] : con_effetto)
        if (n == 0) senza_effetto += "\n  " + c;
    EXPECT_EQ(con_effetto.size(), 10u);
    EXPECT_TRUE(senza_effetto.empty()) << "Coppie di tipi che non cambiano l'esito delle leggi in nessun servizio:" << senza_effetto;
    EXPECT_TRUE(fughe.empty()) << "Uscite diverse senza i dati particolari (fughe del tipo di servizio):" << fughe;
}

// K-013: il nucleo dice "dipende dal tipo di servizio" (Problem::by_service_kind) solo per i controlli che il catalogo dichiara
// (dal_tipo): cosi' la tabella di docs/controlli.md, provata contro il catalogo, dice il vero. Su tutti i pacchetti delle prove.
TEST(Unione, DipendeDalTipoSoloNeiControlliCheLoDichiarano) {
    std::string fuori;
    int dal_tipo = 0;
    for (const PacchettoDiProva& p : pacchetti_delle_prove()) {
        const Lettura l = leggi_pacchetto(p.chiaro);
        if (!l.forma_valida()) continue;
        for (const kzero::Problem& x : kzero::check_package(l.pacchetto)) {
            if (!x.by_service_kind) continue;
            ++dal_tipo;
            const DefinizioneControllo& d = definizione_controllo(x.check);
            if (!d.dal_tipo) fuori += "\n  " + p.nome + ": " + d.codice;
        }
    }
    EXPECT_GT(dal_tipo, 0);
    EXPECT_TRUE(fuori.empty()) << "Problemi che dipendono dal tipo di servizio in controlli che non lo dichiarano:" << fuori;
}

// K-013, con la cassaforte (decisione chiesta prima di scrivere il codice: "uguali sul tipo"): il titolare senza
// --includi-dati-particolari e l'utente con i soli dati personali vedono le stesse cose di quello che dipende dal tipo di
// servizio, con parole diverse: "riservato" per il titolare (i dati li ha, li vede con il parametro), "non verificato" per
// l'altro (non sono calcolati). Il titolare vede come il pacchetto in chiaro senza il parametro (la prova per differenza
// vale anche per lui); per l'utente con i soli dati personali leggi, lavoro e rientri restano "non verificati", come prima.
TEST(Unione, OrariSenzaDatiParticolariConLaCassaforte) {
    const DefinizioneComando* ore = trova_comando("ore");
    ASSERT_TRUE(ore);
    const InMemoria chiaro = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/../esempi/demo");
    const Chiuso c = chiudi(chiaro);
    const auto uscita = [&](const InMemoria* in_chiaro, Visibilita permessi, Visibilita mostra, Formato formato) {
        accesso::LetturaPerComando lc;
        const ValoriCassaforte v = valori(c, permessi);
        lc.lettura = in_chiaro ? leggi_pacchetto(*in_chiaro) : leggi_pacchetto(c.normali, &v);
        lc.visibilita = mostra;
        Parametri par;
        par.formato = formato;
        par.includi_dati_personali = mostra.personali;
        par.includi_dati_particolari = mostra.particolari;
        par.argomenti = {"pacchetto in memoria"};
        par.data = kzero::day_from_ymd(2026, 11, 11);
        par.persona = "P-A";
        return ore_su(*ore, par, std::move(lc)).uscita;
    };
    for (const bool personali : {false, true}) {
        const Visibilita mostra{personali, false};
        for (const Formato f : {Formato::Testo, Formato::Json}) {
            const std::string titolare = uscita(nullptr, Visibilita{true, true}, mostra, f);
            EXPECT_EQ(titolare, uscita(&chiaro, Visibilita{true, true}, mostra, f)) << personali;
            const std::string ufficio = uscita(nullptr, Visibilita{true, false}, mostra, f);
            for (const std::string* u : {&titolare, &ufficio})
                for (const char* regime : {"R-L138", "R-561", "R-234", "servizio disabili", "\"disabili\""})
                    EXPECT_EQ(u->find(regime), std::string::npos) << regime << "\n" << *u;
            if (f == Formato::Testo) {
                EXPECT_NE(titolare.find("  Regimi che dipendono dal tipo di servizio delle corse: riservati, anche quando l'azienda li segue per "
                                        "scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (dato particolare; "
                                        "--includi-dati-particolari)."),
                          std::string::npos)
                    << titolare;
                EXPECT_NE(ufficio.find("  Regimi che dipendono dal tipo di servizio delle corse: non verificati, anche quando l'azienda li segue "
                                       "per scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (servono i dati "
                                       "particolari)."),
                          std::string::npos)
                    << ufficio;
                EXPECT_NE(ufficio.find("Leggi, lavoro e rientri: non verificati"), std::string::npos) << ufficio;
            } else {
                const JsonDati t = JsonDati::parse(titolare), u = JsonDati::parse(ufficio);
                EXPECT_EQ(t.at("persone").at(0).at("regimi_dal_tipo_di_servizio").at("esito"), "riservato");
                EXPECT_EQ(u.at("persone").at(0).at("regimi_dal_tipo_di_servizio").at("esito"), "non_verificato");
                EXPECT_EQ(t.at("persone").at(0).at("giornate").at(0).at("lavoro_contratto_minuti"), "riservato");
                EXPECT_TRUE(u.at("persone").at(0).at("giornate").at(0).at("lavoro_contratto_minuti").is_null());
            }
        }
    }
}

// --- K-014: turni scoperti o senza mezzo senza il motivo (scelta A del supervisore, 5/11) ------------------------------------------

namespace {

// Il demo senza nessun requisito che dipende dal tipo di servizio (usi dei mezzi, autorizzazione del committente, vincolo di
// destinazione).
InMemoria senza_requisiti_del_tipo(InMemoria m) {
    JsonDati r = JsonDati::parse(m.file.at("regolamenti.json"));
    for (JsonDati& x : r.at("regolamenti")) {
        x.at("parametri").erase("usi_dei_mezzi");
        x.at("parametri").erase("autorizzazione_del_committente");
    }
    m.file["regolamenti.json"] = r.dump(2);
    JsonDati n = JsonDati::parse(m.file.at("norme.json"));
    for (JsonDati& x : n.at("norme")) x.erase("usi_per_servizio");
    m.file["norme.json"] = n.dump(2);
    JsonDati v = JsonDati::parse(m.file.at("mezzi.json"));
    for (JsonDati& x : v.at("mezzi")) x.erase("vincolo_destinazione");
    m.file["mezzi.json"] = v.dump(2);
    return m;
}

}  // namespace

// Senza i dati particolari, se il pacchetto ha almeno un requisito che dipende dal tipo di servizio, il motivo di un turno senza
// mezzo non si dice nemmeno per un fermo (una causa che non dipende dal tipo); senza nessun requisito del tipo si dice come
// prima. Con la cassaforte il titolare senza il parametro vede come il pacchetto in chiaro senza il parametro; chi non ha il
// permesso dei dati particolari legge "non verificato" (il suo piano non e' verificato).
TEST(Unione, TurniSenzaMezzoSenzaIlMotivo) {
    const DefinizioneComando* giornata = trova_comando("giornata");
    const DefinizioneComando* controlla = trova_comando("controlla");
    ASSERT_TRUE(giornata && controlla);
    // Il 2026-10-19 ALFA-01 e' in revisione: senza l'assegnazione del mezzo di scorta T-SCUOLA-1 resta senza mezzo.
    InMemoria demo = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/../esempi/demo");
    JsonDati a = JsonDati::parse(demo.file.at("assegnazioni.json"));
    a.at("assegnazioni").erase(0);
    demo.file["assegnazioni.json"] = a.dump(2);
    const InMemoria senza = senza_requisiti_del_tipo(demo);
    ASSERT_TRUE(leggi_pacchetto(senza).forma_valida());
    const auto esegui = [&](const DefinizioneComando& c, accesso::LetturaPerComando lc, Visibilita mostra, Formato f) {
        lc.visibilita = mostra;
        Parametri par;
        par.formato = f;
        par.includi_dati_personali = mostra.personali;
        par.includi_dati_particolari = mostra.particolari;
        par.argomenti = {"pacchetto in memoria"};
        if (&c == controlla) return controlla_su(c, par, std::move(lc)).uscita;
        par.data = kzero::day_from_ymd(2026, 10, 19);
        par.mezzo = "ALFA-01";
        return giornata_su(c, par, std::move(lc)).uscita;
    };
    const auto in_chiaro = [&](const InMemoria& m, const DefinizioneComando& c, Visibilita mostra, Formato f = Formato::Testo) {
        accesso::LetturaPerComando lc;
        lc.lettura = leggi_pacchetto(m);
        return esegui(c, std::move(lc), mostra, f);
    };
    const std::string senza_motivo = "il mezzo previsto ALFA-01 (AA 101 AA) non puo' farlo; il motivo e' riservato, perche' puo' "
                                     "dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari).";
    for (const bool personali : {false, true}) {
        const std::string g = in_chiaro(demo, *giornata, Visibilita{personali, false});
        EXPECT_NE(g.find("TURNO SENZA MEZZO: " + senza_motivo), std::string::npos) << g;
        EXPECT_EQ(g.find("REVISIONE) "), std::string::npos) << g;   // il fermo dell'elenco del mezzo si vede, il motivo no
        const std::string c = in_chiaro(demo, *controlla, Visibilita{personali, false});
        EXPECT_NE(c.find("Avviso K-CTR-079 (mezzi.json, /mezzi/0; il punto preciso con --includi-dati-particolari): Il turno T-SCUOLA-1 "
                         "(Scuola 1) e' senza mezzo il 2026-10-19: " +
                         senza_motivo),
                  std::string::npos)
            << c;
        // Senza requisiti che dipendono dal tipo, il motivo si dice come prima.
        EXPECT_NE(in_chiaro(senza, *giornata, Visibilita{personali, false}).find("TURNO SENZA MEZZO: il mezzo ALFA-01 (AA 101 AA) e' in fermo (REVISIONE)."),
                  std::string::npos);
        EXPECT_NE(in_chiaro(senza, *controlla, Visibilita{personali, false}).find("Avviso K-CTR-079 (fermi.json, /fermi/0): Il turno T-SCUOLA-1"),
                  std::string::npos);
    }
    EXPECT_NE(in_chiaro(demo, *giornata, Visibilita{false, true}).find("e' in fermo (REVISIONE)."), std::string::npos);

    // Cassaforte.
    const Chiuso c = chiudi(demo);
    const auto chiuso = [&](Visibilita permessi, const DefinizioneComando& cmd, Visibilita mostra, Formato f) {
        accesso::LetturaPerComando lc;
        const ValoriCassaforte v = valori(c, permessi);
        lc.lettura = leggi_pacchetto(c.normali, &v);
        return esegui(cmd, std::move(lc), mostra, f);
    };
    for (const bool personali : {false, true})
        for (const Formato f : {Formato::Testo, Formato::Json})
            for (const DefinizioneComando* cmd : {giornata, controlla})
                EXPECT_EQ(chiuso(Visibilita{true, true}, *cmd, Visibilita{personali, false}, f), in_chiaro(demo, *cmd, Visibilita{personali, false}, f))
                    << cmd->nome << " " << personali;
    const std::string ufficio = chiuso(Visibilita{true, false}, *giornata, Visibilita{true, false}, Formato::Testo);
    EXPECT_NE(ufficio.find("TURNO SENZA MEZZO: il mezzo previsto ALFA-01 (AA 101 AA) non puo' farlo; il motivo non e' verificato (servono "
                           "i dati particolari, che l'utente non puo' aprire)."),
              std::string::npos)
        << ufficio;
}

// --- K-014: requisiti che dipendono dal tipo di servizio, prova per differenza -----------------------------------------------
// Criterio di accettazione del K-014 (arbitro): due pacchetti uguali tranne il tipo dichiarato di un servizio, con i requisiti
// veri del demo (mezzi e autisti come sono, senza usi, autorizzazioni o vincoli aggiunti apposta). Senza i dati particolari (di
// base e con i dati personali), in testo e JSON, kzero controlla, kzero giornata e kzero ore danno la stessa uscita tranne:
// - i totali dell'intero pacchetto (anche i problemi che si contano soltanto, e se giornata e ore si fermano per gli errori nei
//   dati: K-ERR-018);
// - per la scelta A del supervisore, il piano e quello che ne segue: in kzero giornata, per i turni il cui piano cambia quel giorno,
//   chi li fa, chi era previsto, il mezzo (anche "a bordo di"), se sono scoperti o senza mezzo, e i totali del giorno; in kzero
//   ore le persone il cui piano cambia nel periodo e la media tra le persone; in kzero controlla i problemi dei controlli fatti
//   sul piano del giorno (quelli che il catalogo dichiara bisognosi delle due classi) che nominano un turno, una persona o un
//   mezzo il cui piano cambia.
// In piu' nelle uscite senza i dati particolari non ci devono essere i testi e le posizioni delle cause dei requisiti del tipo
// (autorizzazione del committente, uso o distrazione del mezzo, vincolo di destinazione) ne' quelli delle altre cause dei turni
// scoperti o senza mezzo (assenza, disponibilita', scadenza, fermo, prestito).

namespace {

const std::vector<std::string> kTipi = {"linea", "scolastico", "disabili", "ncc", "altro"};

// Il demo con il tipo di un servizio cambiato. La descrizione del tipo (obbligatoria per "altro", ammessa per gli altri) c'e'
// in tutte le varianti, cosi' resta uguale nelle due uscite.
InMemoria demo_con_il_tipo(const std::string& servizio, const std::string& tipo) {
    InMemoria m = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/../esempi/demo");
    JsonDati s = JsonDati::parse(m.file.at("servizi.json"));
    bool trovato = false;
    for (JsonDati& x : s.at("servizi"))
        if (x.at("codice") == servizio) {
            x["tipo"] = tipo;
            x["tipo_descrizione"] = "Servizio della prova per differenza";
            trovato = true;
        }
    EXPECT_TRUE(trovato) << servizio;
    m.file["servizi.json"] = s.dump(2);
    return m;
}

// Il piano di un turno in un giorno: chi lo fa, chi era previsto e se un fatto glielo impedisce, il mezzo, quello previsto e
// se un fatto glielo impedisce, il mezzo su cui e' a bordo; con i codici di persone e mezzi.
struct FirmaDelTurno {
    std::string testo;
    std::set<std::string> codici;
};

std::map<std::pair<kzero::Day, std::string>, FirmaDelTurno> piano_di(const kzero::Package& p) {
    std::map<std::pair<kzero::Day, std::string>, FirmaDelTurno> out;
    const kzero::Planner piano(p);
    for (kzero::Day d = p.manifest.period.from; d <= p.manifest.period.to; ++d)
        for (const kzero::ShiftDay& sd : piano.day(d)) {
            FirmaDelTurno f;
            const auto codice = [&f](const auto* x) {
                if (!x) return std::string("-");
                f.codici.insert(x->code);
                return x->code;
            };
            f.testo = codice(sd.person) + "|" + codice(sd.planned) + "|" + std::to_string(static_cast<int>(sd.person_impediment)) + "|" +
                      codice(sd.vehicle) + "|" + codice(sd.planned_vehicle) + "|" + std::to_string(static_cast<int>(sd.vehicle_impediment)) +
                      "|" + codice(sd.aboard);
            out[{d, sd.shift->code}] = std::move(f);
        }
    return out;
}

// Dove il piano dei due pacchetti cambia: i giorni, i turni di quei giorni e i codici dei turni, delle persone e dei mezzi
// coinvolti.
struct PianoCambiato {
    std::set<kzero::Day> giorni;
    std::set<std::pair<kzero::Day, std::string>> turni;
    std::set<std::string> codici;
    bool vuoto() const { return turni.empty(); }
};

PianoCambiato piano_cambiato(const kzero::Package& a, const kzero::Package& b) {
    const auto pa = piano_di(a), pb = piano_di(b);
    PianoCambiato c;
    const auto segna = [&c](const std::pair<kzero::Day, std::string>& k, const FirmaDelTurno* x) {
        c.giorni.insert(k.first);
        c.turni.insert(k);
        c.codici.insert(k.second);
        if (x) c.codici.insert(x->codici.begin(), x->codici.end());
    };
    for (const auto& [k, f] : pa) {
        const auto it = pb.find(k);
        if (it == pb.end() || it->second.testo != f.testo) {
            segna(k, &f);
            if (it != pb.end()) segna(k, &it->second);
        }
    }
    for (const auto& [k, f] : pb)
        if (!pa.count(k)) segna(k, &f);
    return c;
}

// Il testo nomina uno dei codici (come parola intera: "P-C" non e' in "P-CONTRATTO")?
bool nomina(const std::string& testo, const std::set<std::string>& codici) {
    const auto parte = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'; };
    for (const std::string& c : codici)
        for (std::size_t i = testo.find(c); i != std::string::npos; i = testo.find(c, i + 1)) {
            const bool prima = i == 0 || !parte(testo[i - 1]);
            const bool dopo = i + c.size() == testo.size() || !parte(testo[i + c.size()]);
            if (prima && dopo) return true;
        }
    return false;
}

// I controlli fatti sul piano del giorno: quelli che il catalogo dichiara bisognosi di tutte e due le classi (chi fa i turni
// dipende dai dati personali, i mezzi anche dagli usi richiesti per tipo di servizio) e, dal K-017, i controlli dei turni
// (DefinizioneControllo::turni: richiedono i dati personali; senza i particolari mostrano solo i problemi certi).
const std::set<std::string>& controlli_del_piano() {
    static const std::set<std::string> c = [] {
        std::set<std::string> out;
        for (const DefinizioneControllo& d : catalogo_controlli())
            if (d.richiede_personali && (d.richiede_particolari || d.turni)) out.insert(d.codice);
        return out;
    }();
    return c;
}

std::vector<std::string> righe(const std::string& testo) {
    std::vector<std::string> v;
    std::istringstream in(testo);
    for (std::string r; std::getline(in, r);) v.push_back(r);
    return v;
}

// kzero controlla senza i totali e senza i problemi del piano che nominano un turno, una persona o un mezzo il cui piano cambia.
std::string controlla_da_confrontare(const std::string& uscita, Formato f, const PianoCambiato& c) {
    const auto del_piano = [&c](const std::string& codice, const std::string& testo) {
        return controlli_del_piano().count(codice) && nomina(testo, c.codici);
    };
    if (f == Formato::Json) {
        JsonDati j = JsonDati::parse(uscita);
        for (const char* k : {"riepilogo", "problemi_riservati"}) j.erase(k);
        JsonDati problemi = JsonDati::array();
        for (const JsonDati& x : j.at("problemi"))
            if (!del_piano(x.at("codice").get<std::string>(), x.at("messaggio").get<std::string>())) problemi.push_back(x);
        j["problemi"] = problemi;
        return j.dump(1);
    }
    static const std::regex problema(R"(^(Errore|Avviso) (K-CTR-[0-9]{3}) .*)");
    std::string out;
    for (const std::string& r : righe(uscita)) {
        if (r.rfind("Riepilogo:", 0) == 0 || r.rfind("Problemi sui dati particolari (salute), non elencati", 0) == 0) continue;
        std::smatch m;
        if (std::regex_match(r, m, problema) && del_piano(m[2].str(), r)) continue;
        out += r + "\n";
    }
    return out;
}

// kzero giornata senza i totali e senza il piano dei turni che cambiano quel giorno.
std::string giornata_da_confrontare(const std::string& uscita, Formato f, kzero::Day d, const PianoCambiato& c) {
    const bool cambia = c.giorni.count(d) > 0;
    if (f == Formato::Json) {
        JsonDati j = JsonDati::parse(uscita);
        j.erase("controllo");
        if (cambia) j.erase("totali");
        for (JsonDati& t : j.at("turni"))
            if (c.turni.count({d, t.at("codice").get<std::string>()}))
                for (const char* k : {"persona", "assegnazione", "persona_prevista", "scoperto", "motivo_scoperto", "mezzo", "mezzo_da",
                                      "mezzo_del_turno", "posizione_mezzo", "mezzo_previsto", "senza_mezzo", "motivo_senza_mezzo",
                                      "a_bordo_di"})
                    t.erase(k);
        return j.dump(1);
    }
    std::string out, turno;
    for (const std::string& r : righe(uscita)) {
        if (r.rfind("Controllo del pacchetto:", 0) == 0) continue;
        if (cambia && r.rfind("Totali:", 0) == 0) continue;
        if (!r.empty() && r[0] != ' ') turno = r.substr(0, r.find(' '));
        if (c.turni.count({d, turno}))
            if (r.rfind("   Persona:", 0) == 0 || r.rfind("   Prevista:", 0) == 0 || r.rfind("   Mezzo:", 0) == 0 ||
                r.rfind("   A bordo del mezzo:", 0) == 0)
                continue;
        out += r + "\n";
    }
    return out;
}

// kzero ore senza i totali e senza le persone il cui piano cambia (con la media tra le persone).
std::string ore_da_confrontare(const std::string& uscita, Formato f, const PianoCambiato& c) {
    if (f == Formato::Json) {
        JsonDati j = JsonDati::parse(uscita);
        j.erase("controllo");
        if (!c.vuoto()) j.erase("media_tra_le_persone");
        JsonDati persone = JsonDati::array();
        for (const JsonDati& p : j.at("persone"))
            if (!c.codici.count(p.at("codice").get<std::string>())) persone.push_back(p);
        j["persone"] = persone;
        return j.dump(1);
    }
    std::string out;
    bool salta = false;
    for (const std::string& r : righe(uscita)) {
        if (r.rfind("Controllo del pacchetto:", 0) == 0) continue;
        if (!c.vuoto() && r.rfind("Media tra le ", 0) == 0) continue;
        if (r.rfind("Persona ", 0) == 0) {
            const std::string codice = r.substr(8, r.find_first_of(" ,", 8) - 8);   // "Persona P-C (Verdi Carlo), ...": P-C
            salta = c.codici.count(codice) > 0;
        } else if (!r.empty() && r[0] != ' ') {
            salta = false;
        }
        if (!salta) out += r + "\n";
    }
    return out;
}

// I testi e le posizioni delle cause dei turni scoperti o senza mezzo e dei requisiti del tipo che compaiono nell'uscita.
const std::vector<std::string> kCause = {
    // Requisiti che dipendono dal tipo di servizio.
    "autorizzazione del committente", "che chiede l'uso", "non ha un'autorizzazione a quell'uso", "(distrazione) non vale",
    "vincolo di destinazione", "K-CTR-069", "K-CTR-072",
    // Le altre cause dei turni scoperti o senza mezzo.
    "e' in fermo", "e' assente", "non e' disponibile in quegli orari", "e' scaduta. Rimedio", "non vale. Rimedio",
    "non vale quel giorno", "il prestito della persona prevista", "il prestito del mezzo", "fermi.json"};

std::string cause_visibili(const std::string& uscita, Formato f) {
    std::string out;
    for (const std::string& c : kCause)
        if (uscita.find(c) != std::string::npos) out += " [" + c + "]";
    // Le posizioni di K-CTR-078 e 079: la persona o il mezzo previsto, mai il fatto.
    if (f == Formato::Json && !uscita.empty() && uscita.front() == '{') {
        const JsonDati j = JsonDati::parse(uscita);
        std::vector<const JsonDati*> problemi;
        if (j.contains("problemi") && j.at("problemi").is_array())
            for (const JsonDati& x : j.at("problemi")) problemi.push_back(&x);
        if (j.contains("persone"))
            for (const JsonDati& p : j.at("persone"))
                if (p.at("problemi").is_array())
                    for (const JsonDati& x : p.at("problemi")) problemi.push_back(&x);
        static const std::regex posizione(R"(^/(persone|mezzi)/[0-9]+$)");
        for (const JsonDati* x : problemi) {
            const std::string codice = x->at("codice").get<std::string>();
            if (codice != "K-CTR-078" && codice != "K-CTR-079") continue;
            if (!x->contains("posizione")) continue;   // kzero ore: i problemi della persona non hanno la posizione
            const std::string p = x->at("posizione").at("puntatore").get<std::string>();
            if (!std::regex_match(p, posizione) || x->value("posizione_completa_con", "") != "--includi-dati-particolari")
                out += " [posizione " + codice + " " + p + "]";
        }
    } else {
        static const std::regex riga(R"((K-CTR-07[89]) \(([^)]*)\))");
        static const std::regex buona(R"(^(persone\.json, /persone|mezzi\.json, /mezzi)/[0-9]+; il punto preciso con --includi-dati-particolari$)");
        for (auto it = std::sregex_iterator(uscita.begin(), uscita.end(), riga); it != std::sregex_iterator(); ++it)
            if (!std::regex_match((*it)[2].str(), buona)) out += " [posizione " + (*it)[1].str() + " " + (*it)[2].str() + "]";
    }
    return out;
}

// L'esito dei requisiti con tutti i dati: i problemi dei requisiti e dei turni scoperti o senza mezzo.
std::string esito_dei_requisiti(const Lettura& l) {
    const Resoconto r = controlla_lettura(l, Visibilita{true, true});
    std::string out;
    for (const ProblemaPresentato& p : r.problemi)
        if (p.codice == "K-CTR-067" || p.codice == "K-CTR-068" || p.codice == "K-CTR-069" || p.codice == "K-CTR-072" ||
            p.codice == "K-CTR-078" || p.codice == "K-CTR-079")
            out += p.codice + " " + p.messaggio + "\n";
    return out;
}

struct EsitoDelServizio {
    int coppie = 0;
    std::map<std::string, bool> con_effetto;   // coppia di tipi -> i requisiti o il piano cambiano
    std::string fughe;
};

// Le 10 coppie di tipi su un servizio.
EsitoDelServizio prova_per_differenza_dei_requisiti(const std::string& servizio) {
    const DefinizioneComando* controlla = trova_comando("controlla");
    const DefinizioneComando* giornata = trova_comando("giornata");
    const DefinizioneComando* ore = trova_comando("ore");
    EsitoDelServizio esito;
    // Ogni variante si legge una volta sola.
    std::map<std::string, Lettura> letture;
    for (const std::string& t : kTipi) letture.emplace(t, leggi_pacchetto(demo_con_il_tipo(servizio, t)));
    const auto esegui = [&](const Lettura& l, const DefinizioneComando& c, Parametri par) {
        accesso::LetturaPerComando lc;
        lc.lettura = l;
        lc.visibilita = Visibilita{par.includi_dati_personali, par.includi_dati_particolari};
        par.argomenti = {"pacchetto in memoria"};
        try {
            if (&c == controlla) return controlla_su(c, par, std::move(lc));
            if (&c == ore) return ore_su(c, par, std::move(lc));
            return giornata_su(c, par, std::move(lc));
        } catch (const ErroreKZero& e) {   // es. K-ERR-018: il pacchetto ha errori nei dati
            return Risultato{e.definizione().codice + " " + e.messaggio(), 1};
        }
    };
    // I giorni delle corse del servizio (il primo e l'ultimo, nel piano del primo tipo).
    std::vector<kzero::Day> giorni_del_servizio;
    {
        const kzero::Package& p = letture.at(kTipi.front()).pacchetto;
        const kzero::Planner piano(p);
        for (kzero::Day d = p.manifest.period.from; d <= p.manifest.period.to; ++d)
            for (const kzero::ShiftDay& sd : piano.day(d))
                for (const kzero::PlannedItem& it : sd.items)
                    if (it.trip)
                        for (const kzero::Ref& s : it.trip->services)
                            if (s.code == servizio && (giorni_del_servizio.empty() || giorni_del_servizio.back() != d))
                                giorni_del_servizio.push_back(d);
        EXPECT_FALSE(giorni_del_servizio.empty()) << servizio;
        if (giorni_del_servizio.size() > 2) giorni_del_servizio.erase(giorni_del_servizio.begin() + 1, giorni_del_servizio.end() - 1);
    }
    for (std::size_t i = 0; i < kTipi.size(); ++i)
        for (std::size_t k = i + 1; k < kTipi.size(); ++k) {
            ++esito.coppie;
            const std::string tipi_coppia = kTipi[i] + " <-> " + kTipi[k];
            const std::string coppia = servizio + " " + tipi_coppia;
            const Lettura& a = letture.at(kTipi[i]);
            const Lettura& b = letture.at(kTipi[k]);
            EXPECT_TRUE(a.forma_valida() && b.forma_valida()) << coppia;
            const PianoCambiato cambiato = piano_cambiato(a.pacchetto, b.pacchetto);
            // Con i dati particolari il tipo cambia i requisiti o il piano (altrimenti la coppia non proverebbe niente).
            esito.con_effetto[tipi_coppia] = esito_dei_requisiti(a) != esito_dei_requisiti(b) || !cambiato.vuoto();
            std::vector<kzero::Day> giorni = giorni_del_servizio;
            if (!cambiato.vuoto()) {
                giorni.push_back(*cambiato.giorni.begin());
                giorni.push_back(*cambiato.giorni.rbegin());
            }
            std::sort(giorni.begin(), giorni.end());
            giorni.erase(std::unique(giorni.begin(), giorni.end()), giorni.end());
            for (const bool personali : {false, true})
                for (const Formato formato : {Formato::Testo, Formato::Json}) {
                    Parametri par;
                    par.formato = formato;
                    par.includi_dati_personali = personali;
                    const std::string come = std::string(personali ? ", --includi-dati-personali" : "") + (formato == Formato::Json ? ", json" : ", testo");
                    const auto confronta = [&](const std::string& nome, const std::string& x, const std::string& y) {
                        if (x != y) esito.fughe += "\n  " + coppia + ", " + nome + come + ": " + prima_differenza(x, y);
                    };
                    const auto cause = [&](const std::string& nome, const Risultato& r, const std::string& tipo) {
                        const std::string c = cause_visibili(r.uscita, formato);
                        if (!c.empty()) esito.fughe += "\n  " + servizio + " " + tipo + ", " + nome + come + ": cause visibili" + c;
                    };
                    const Risultato ca = esegui(a, *controlla, par), cb = esegui(b, *controlla, par);
                    cause("controlla", ca, kTipi[i]);
                    cause("controlla", cb, kTipi[k]);
                    confronta("controlla", controlla_da_confrontare(ca.uscita, formato, cambiato), controlla_da_confrontare(cb.uscita, formato, cambiato));
                    Parametri po = par;
                    po.dal = a.pacchetto.manifest.period.from;
                    po.al = a.pacchetto.manifest.period.to;
                    const Risultato oa = esegui(a, *ore, po), ob = esegui(b, *ore, po);
                    cause("ore", oa, kTipi[i]);
                    cause("ore", ob, kTipi[k]);
                    // Con errori nei dati giornata e ore si fermano (K-ERR-018): se si fermano tutti e due o no e' un totale.
                    const bool fermi = oa.codice != 0 || ob.codice != 0;
                    if (!fermi) confronta("ore", ore_da_confrontare(oa.uscita, formato, cambiato), ore_da_confrontare(ob.uscita, formato, cambiato));
                    for (const kzero::Day d : giorni) {
                        Parametri pg = par;
                        pg.data = d;
                        const Risultato ga = esegui(a, *giornata, pg), gb = esegui(b, *giornata, pg);
                        const std::string nome = "giornata del " + kzero::text_from_day(d);
                        cause(nome, ga, kTipi[i]);
                        cause(nome, gb, kTipi[k]);
                        if (!fermi)
                            confronta(nome, giornata_da_confrontare(ga.uscita, formato, d, cambiato),
                                      giornata_da_confrontare(gb.uscita, formato, d, cambiato));
                    }
                }
        }
    return esito;
}

// Le coppie della prova sono quelle in cui, con i dati particolari, il tipo cambia i requisiti o il piano (altrimenti non
// proverebbero niente): devono essere esattamente quelle attese, cosi' un requisito non riconosciuto si vede. Le altre coppie
// (nel demo NCC e "altro" chiedono lo stesso uso, e scolastico e disabili gli stessi usi) girano lo stesso, come controllo in
// piu' delle fughe, ma non contano.
void controlla_esito(const std::string& servizio, const EsitoDelServizio& e, const std::set<std::string>& attese) {
    EXPECT_EQ(e.coppie, 10) << servizio;
    std::set<std::string> con_effetto;
    std::string senza_effetto;
    for (const auto& [c, si] : e.con_effetto) {
        if (si) con_effetto.insert(c);
        else senza_effetto += " [" + c + "]";
    }
    std::cout << "[ " << servizio << " ] coppie della prova (il tipo cambia i requisiti o il piano): " << con_effetto.size()
              << "; altre coppie provate:" << (senza_effetto.empty() ? " nessuna" : senza_effetto)
              << "; fughe: " << (e.fughe.empty() ? "nessuna" : "SI") << "\n";
    EXPECT_EQ(con_effetto, attese) << servizio;
    EXPECT_TRUE(e.fughe.empty()) << "Uscite diverse senza i dati particolari (fughe del tipo di servizio):" << e.fughe;
}

}  // namespace

// S-SCU-AM (scolastico): come servizio per disabili R-TN chiede l'autorizzazione del committente CVA, che P-F e P-G non hanno
// (K-CTR-068); come linea le norme chiedono l'uso LINEA, che i minibus non hanno (K-CTR-069).
TEST(Unione, RequisitiSenzaDatiParticolariScuolaAndataMattina) {
    const EsitoDelServizio e = prova_per_differenza_dei_requisiti("S-SCU-AM");
    controlla_esito("S-SCU-AM", e,
                    {"linea <-> scolastico", "linea <-> disabili", "linea <-> ncc", "linea <-> altro", "scolastico <-> disabili",
                     "disabili <-> ncc", "disabili <-> altro"});
    const Lettura disabili = leggi_pacchetto(demo_con_il_tipo("S-SCU-AM", "disabili"));
    const std::string r = esito_dei_requisiti(disabili);
    EXPECT_NE(r.find("K-CTR-068 Nel turno T-SCUOLA-2 (Scuola 2) la persona P-F (Moretti Luca) guida per il servizio S-SCU-AM"), std::string::npos) << r;
    EXPECT_NE(r.find("che chiede un'autorizzazione del committente CVA"), std::string::npos) << r;
}

// S-VAL-3 (disabili) sul minibus ALFA-03, il cui vincolo di destinazione ammette solo i servizi per disabili: con ogni altro tipo
// K-CTR-072; come linea anche l'uso LINEA, che ALFA-03 non ha (K-CTR-069).
TEST(Unione, RequisitiSenzaDatiParticolariCentroDiurno) {
    const EsitoDelServizio e = prova_per_differenza_dei_requisiti("S-VAL-3");
    controlla_esito("S-VAL-3", e,
                    {"linea <-> scolastico", "linea <-> disabili", "linea <-> ncc", "linea <-> altro", "scolastico <-> disabili",
                     "disabili <-> ncc", "disabili <-> altro"});
    const std::string scolastico = esito_dei_requisiti(leggi_pacchetto(demo_con_il_tipo("S-VAL-3", "scolastico")));
    EXPECT_NE(scolastico.find("K-CTR-072 Nel turno T-VAL-3 (Valfonda 3) il mezzo ALFA-03 (AA 103 AA) fa il servizio S-VAL-3"), std::string::npos)
        << scolastico;
    const std::string linea = esito_dei_requisiti(leggi_pacchetto(demo_con_il_tipo("S-VAL-3", "linea")));
    EXPECT_NE(linea.find("che chiede l'uso LINEA"), std::string::npos) << linea;
}

// S-LIN-B610 (linea) sull'autobus ALFA-05, che ha l'uso NCC solo fino al 2027-06-30 (distrazione): come NCC dal 2027-07-01 i
// turni con ALFA-05 restano senza mezzo (K-CTR-079). Il piano cambia: il 2027-07-07 T-PRIMO, T-SECONDO e T-NOTTE sono senza
// mezzo e T-SECONDO non e' piu' scoperto (senza mezzo non serve la CQC scaduta di P-C).
TEST(Unione, RequisitiSenzaDatiParticolariLineaB610) {
    const EsitoDelServizio e = prova_per_differenza_dei_requisiti("S-LIN-B610");
    controlla_esito("S-LIN-B610", e,
                    {"linea <-> ncc", "linea <-> altro", "scolastico <-> ncc", "scolastico <-> altro", "disabili <-> ncc",
                     "disabili <-> altro"});
    const Lettura linea = leggi_pacchetto(demo_con_il_tipo("S-LIN-B610", "linea"));
    const Lettura ncc = leggi_pacchetto(demo_con_il_tipo("S-LIN-B610", "ncc"));
    const kzero::Day d = kzero::day_from_ymd(2027, 7, 7);
    const auto turno = [d](const kzero::Package& p, const std::string& codice) {
        for (const kzero::ShiftDay& sd : kzero::Planner(p).day(d))
            if (sd.shift->code == codice) return std::make_pair(sd.person != nullptr, sd.vehicle != nullptr);
        ADD_FAILURE() << codice;
        return std::make_pair(false, false);
    };
    for (const char* t : {"T-PRIMO", "T-SECONDO", "T-NOTTE"}) {
        EXPECT_TRUE(turno(linea.pacchetto, t).second) << t;
        EXPECT_FALSE(turno(ncc.pacchetto, t).second) << t;
    }
    EXPECT_FALSE(turno(linea.pacchetto, "T-SECONDO").first);   // scoperto: la CQC di P-C e' scaduta
    EXPECT_TRUE(turno(ncc.pacchetto, "T-SECONDO").first);      // senza mezzo nessuno controlla la CQC
    EXPECT_NE(esito_dei_requisiti(ncc).find("all'uso NCC (distrazione) non vale"), std::string::npos);
}

// La ricerca delle cause non e' vuota: con i dati particolari (e personali) le cause si vedono.
TEST(Unione, RequisitiConDatiParticolariLeCauseSiVedono) {
    const DefinizioneComando* controlla = trova_comando("controlla");
    std::string tutte;
    for (const auto& [s, t] : std::vector<std::pair<std::string, std::string>>{
             {"S-SCU-AM", "disabili"}, {"S-VAL-3", "scolastico"}, {"S-VAL-3", "linea"}, {"S-LIN-B610", "ncc"}}) {
        accesso::LetturaPerComando lc;
        lc.lettura = leggi_pacchetto(demo_con_il_tipo(s, t));
        lc.visibilita = Visibilita{true, true};
        Parametri par;
        par.includi_dati_personali = par.includi_dati_particolari = true;
        par.argomenti = {"pacchetto in memoria"};
        tutte += controlla_su(*controlla, par, std::move(lc)).uscita;
    }
    for (const char* c : {"autorizzazione del committente", "che chiede l'uso", "(distrazione) non vale", "vincolo di destinazione",
                          "e' assente", "e' scaduta. Rimedio", "K-CTR-069", "K-CTR-072"})
        EXPECT_NE(tutte.find(c), std::string::npos) << c;
}

// --- K-014, punto 4: la prova mancante del K-013 (sabotaggio B2) ----------------------------------------------------------
// "Nessuna legge vale" (K-CTR-107) dipende dal tipo di servizio quando una legge sugli orari ne dipende (KindDependence::law).
// Una legge sugli orari ha regole sul lavoro, sulla guida o sui riposi: nel demo le leggi che dipendono dal tipo hanno sempre
// anche regole sul lavoro (L. 138, D.Lgs. 234), quindi una "law" calcolata guardando solo il lavoro non si vedeva. Qui le norme
// del demo hanno una sola legge che dipende dal tipo, il Reg. 561, con regole solo su guida e riposi: senza i dati particolari
// "nessuna legge vale" e' riservato (K-CTR-107 si conta soltanto, in kzero ore "riservato").
TEST(Unione, NessunaLeggeRiservataConLaSolaLeggeDelTipoSuGuidaERiposi) {
    InMemoria m = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/../esempi/demo");
    JsonDati n = JsonDati::parse(m.file.at("norme.json"));
    JsonDati regimi = JsonDati::array();
    for (JsonDati& r : n.at("norme").at(0).at("regimi")) {
        const std::string c = r.at("codice").get<std::string>();
        if (c == "R-L138" || c == "R-234") continue;   // le leggi che dipendono dal tipo con regole sul lavoro
        r.erase("esclude");                            // il Reg. 561 escludeva la L. 138
        regimi.push_back(r);
    }
    n.at("norme").at(0)["regimi"] = regimi;
    m.file["norme.json"] = n.dump(2);
    const Lettura l = leggi_pacchetto(m);
    ASSERT_TRUE(l.forma_valida());

    // Nel nucleo: il solo regime che dipende dal tipo e' il Reg. 561, una legge sugli orari senza regole sul lavoro.
    const kzero::KindDependence k = kzero::kind_dependence(l.pacchetto.norms.at(0));
    ASSERT_EQ(k.regimes.size(), 1u);
    EXPECT_EQ(k.regimes.front()->code, "R-561");
    for (const kzero::WorkRule& w : k.regimes.front()->rules) EXPECT_NE(w.family, kzero::RuleFamily::Work) << w.code;
    EXPECT_FALSE(k.work);
    EXPECT_TRUE(k.law);
    int nessuna_legge = 0;
    for (const kzero::Problem& x : kzero::check_package(l.pacchetto))
        if (x.check == Check::EmployeeWithoutLaw) {
            ++nessuna_legge;
            EXPECT_TRUE(x.by_service_kind);
        }
    EXPECT_GT(nessuna_legge, 0);

    // Nelle uscite.
    const Resoconto r = controlla_lettura(l, Visibilita{true, true});
    ASSERT_EQ(r.errori_nei_dati(), 0);
    for (const bool personali : {false, true}) {
        const Resoconto base = controlla_lettura(l, Visibilita{personali, false});
        for (const ProblemaPresentato& p : base.problemi) EXPECT_NE(p.codice, "K-CTR-107") << p.messaggio;
        EXPECT_GE(base.avvisi_riservati, nessuna_legge);
        const DefinizioneComando* ore = trova_comando("ore");
        accesso::LetturaPerComando lc;
        lc.lettura = l;
        lc.visibilita = Visibilita{personali, false};
        Parametri par;
        par.formato = Formato::Json;
        par.includi_dati_personali = personali;
        par.argomenti = {"pacchetto in memoria"};
        par.dal = kzero::day_from_ymd(2026, 11, 9);
        par.al = kzero::day_from_ymd(2026, 11, 15);
        const JsonDati j = JsonDati::parse(ore_su(*ore, par, std::move(lc)).uscita);
        int giornate = 0;
        for (const JsonDati& p : j.at("persone"))
            for (const JsonDati& g : p.at("giornate")) {
                ++giornate;
                EXPECT_EQ(g.at("nessuna_legge"), "riservato") << p.at("codice") << " " << g.at("data");
            }
        EXPECT_GT(giornate, 0);
    }
    bool visibile = false;
    for (const ProblemaPresentato& p : r.problemi) visibile = visibile || p.codice == "K-CTR-107";
    EXPECT_TRUE(visibile);   // con i dati particolari si vede
}

// K-014: lo stesso turno scoperto per cause diverse (qui T-SECONDO: un'assenza di P-C il 2027-06-30 e la sua CQC scaduta dal
// 2027-07-07), senza i dati particolari, e' un problema solo con tutti i giorni, e il riepilogo lo conta una volta: contarlo due
// volte direbbe quante cause diverse ci sono. Con i dati particolari due problemi, ognuno con la sua causa.
TEST(Unione, TurnoScopertoPerCauseDiverseUnProblemaSolo) {
    InMemoria m = da_cartella(std::string(KZERO_CARTELLA_PROVE) + "/../esempi/demo");
    JsonDati a = JsonDati::parse(m.file.at("assenze.json"));
    a.at("assenze").push_back({{"persona", "P-C"}, {"tipo", "FERIE"}, {"dal", "2027-06-30"}, {"al", "2027-06-30"}});
    m.file["assenze.json"] = a.dump(2);
    const Lettura l = leggi_pacchetto(m);
    ASSERT_TRUE(l.forma_valida());
    const auto del_secondo = [](const Resoconto& r) {
        std::vector<const ProblemaPresentato*> v;
        for (const ProblemaPresentato& p : r.problemi)
            if (p.codice == "K-CTR-078" && p.messaggio.find("T-SECONDO") != std::string::npos) v.push_back(&p);
        return v;
    };
    const Resoconto tutti = controlla_lettura(l, Visibilita{true, true});
    const auto due = del_secondo(tutti);
    ASSERT_EQ(due.size(), 2u);
    for (const bool personali : {false, true}) {
        const Resoconto r = controlla_lettura(l, Visibilita{personali, false});
        const auto uno = del_secondo(r);
        ASSERT_EQ(uno.size(), 1u) << personali;
        EXPECT_EQ(uno.front()->tutti_i_giorni.size(), due[0]->tutti_i_giorni.size() + due[1]->tutti_i_giorni.size());
        EXPECT_NE(uno.front()->messaggio.find("il motivo e' riservato"), std::string::npos);
        EXPECT_EQ(r.avvisi, tutti.avvisi - 1);
    }
}

// --- K-017: il piano di chi non apre i dati particolari (scelta A del supervisore, 11/11) --------------------------------------
// Il tipo dei servizi e dei gruppi e' un dato particolare: per chi non puo' leggerlo non e' noto, mai "altro". Un fatto del piano
// che dipende dal tipo si valuta per ogni tipo possibile: uguale per tutti = certo, diverso = non verificato. Criteri (punto 5 del
// mandato), su varianti del demo che cambiano solo il tipo di un servizio (verso ogni altro tipo), lette dal titolare (tutti i
// permessi) e da chi ha i soli dati personali, chiuse in memoria:
// (a) per chi ha i soli dati personali kzero giornata e kzero controlla (testo e JSON, di base e con i dati personali) sono
//     identiche tra le varianti;
// (b) ogni risultato del piano dato per certo (chi fa il turno, il mezzo, il mezzo su cui e' a bordo) coincide con quello del
//     titolare in ogni variante. Le varianti in cui il titolare ha errori nei dati (la giornata si ferma, K-ERR-018) per (b) si
//     saltano e si elencano.

namespace {

// I risultati del piano di un pacchetto, turno per turno e giorno per giorno, con quello che e' verificato.
struct EsitoDelTurno {
    std::string persona, mezzo, a_bordo;   // "-" = nessuno
    bool persona_certa = true, mezzo_certo = true, a_bordo_certo = true;
};
using PianoVerificato = std::map<std::pair<kzero::Day, std::string>, EsitoDelTurno>;

// Tutti i giorni del periodo, oppure un giorno solo.
PianoVerificato piano_verificato(const kzero::Package& p, std::optional<kzero::Day> solo = std::nullopt) {
    PianoVerificato out;
    const kzero::Planner piano(p);
    const auto codice = [](const auto* x) { return x ? x->code : std::string("-"); };
    for (kzero::Day d = solo.value_or(p.manifest.period.from); d <= solo.value_or(p.manifest.period.to); ++d)
        for (const kzero::ShiftDay& sd : piano.day(d))
            out[{d, sd.shift->code}] = {codice(sd.person), codice(sd.vehicle), codice(sd.aboard), sd.person_verified, sd.vehicle_verified,
                                        sd.aboard_verified};
    return out;
}

// Un pacchetto chiuso in memoria, letto da chi ha tutti i permessi e da chi ha i soli dati personali.
struct DueLetture {
    Chiuso chiuso;
    Lettura titolare, personali;
};

DueLetture due_letture(const InMemoria& chiaro) {
    DueLetture d{chiudi(chiaro), {}, {}};
    const ValoriCassaforte tutti = valori(d.chiuso, {true, true}), personali = valori(d.chiuso, {true, false});
    d.titolare = leggi_pacchetto(d.chiuso.normali, &tutti);
    d.personali = leggi_pacchetto(d.chiuso.normali, &personali);
    return d;
}

Risultato esegui_su(const Lettura& l, const std::string& comando, Parametri par) {
    accesso::LetturaPerComando lc;
    lc.lettura = l;
    lc.visibilita = Visibilita{par.includi_dati_personali, par.includi_dati_particolari};
    par.argomenti = {"pacchetto in memoria"};
    const DefinizioneComando& c = *trova_comando(comando);
    try {
        if (comando == "controlla") return controlla_su(c, par, std::move(lc));
        return giornata_su(c, par, std::move(lc));
    } catch (const ErroreKZero& e) {
        return Risultato{e.definizione().codice + " " + e.messaggio(), 1};
    }
}

// I totali di una giornata JSON contano solo cio' che e' certo: devono venire dai turni mostrati (un risultato non verificato e'
// null). Restituisce cosa non torna.
std::string totali_della_giornata(const std::string& uscita) {
    const JsonDati j = JsonDati::parse(uscita);
    long long scoperti = 0, senza_mezzo = 0, non_verificati = 0;
    std::set<std::string> persone, mezzi;
    for (const JsonDati& t : j.at("turni")) {
        scoperti += t.at("scoperto") == true ? 1 : 0;
        senza_mezzo += t.at("senza_mezzo") == true ? 1 : 0;
        non_verificati += t.at("non_verificato").is_null() ? 0 : 1;
        if (!t.at("persona").is_null()) persone.insert(t.at("persona").at("codice").get<std::string>());
        if (!t.at("mezzo").is_null()) mezzi.insert(t.at("mezzo").at("codice").get<std::string>());
        // Un risultato non verificato non si mostra come certo.
        const JsonDati& nv = t.at("non_verificato");
        if (!nv.is_null() && nv.at("persona") == true && (!t.at("persona").is_null() || !t.at("scoperto").is_null()))
            return "turno " + t.at("codice").get<std::string>() + ": persona non verificata mostrata come certa";
        if (!nv.is_null() && nv.at("mezzo") == true && (!t.at("mezzo").is_null() || !t.at("senza_mezzo").is_null()))
            return "turno " + t.at("codice").get<std::string>() + ": mezzo non verificato mostrato come certo";
        if (!nv.is_null() && nv.at("a_bordo") == true && !t.at("a_bordo_di").is_null())
            return "turno " + t.at("codice").get<std::string>() + ": mezzo a bordo non verificato mostrato come certo";
    }
    const JsonDati& tot = j.at("totali");
    std::string male;
    if (tot.at("scoperti") != scoperti) male += " scoperti";
    if (tot.at("senza_mezzo") != senza_mezzo) male += " senza_mezzo";
    if (tot.at("non_verificati") != non_verificati) male += " non_verificati";
    if (tot.at("persone") != persone.size()) male += " persone";
    if (tot.at("mezzi") != mezzi.size()) male += " mezzi";
    return male;
}

struct EsitoDelPiano {
    std::string fughe;                       // (a): uscite diverse tra le varianti per chi ha i soli dati personali
    std::string sbagliati;                   // (b): un risultato certo diverso da quello del titolare
    std::vector<std::string> con_errori;     // varianti saltate per (b): il titolare ha errori nei dati
    int certi = 0, non_verificati = 0;       // turni nei giorni del periodo (varianti senza errori)
    int varianti = 0;
};

// Quanti problemi dei controlli dei turni il resoconto di kzero controlla mostra e quanti conta tra i non verificati, per chi ha
// i soli dati personali, e quanti ne dice la stessa regola applicata ai problemi del nucleo (problemi_per_giorno, che la prova
// dei 375 pacchetti confronta con chi ha tutti i dati): devono coincidere. Restituisce cosa non torna.
std::string resoconto_dei_turni(const Lettura& personali) {
    const Visibilita v{true, false};
    const Resoconto r = controlla_lettura(personali, v);
    std::set<std::string> dei_turni;
    for (const DefinizioneControllo& d : catalogo_controlli())
        if (d.turni) dei_turni.insert(d.codice);
    int mostrati = 0;
    for (const ProblemaPresentato& p : r.problemi) mostrati += dei_turni.count(p.codice) ? 1 : 0;
    std::vector<kzero::Problem> problemi = tutti_i_problemi(personali);
    if (motivo_dei_turni_riservato(personali.pacchetto, v)) problemi = turni_senza_motivo(std::move(problemi), personali.pacchetto, true);
    int attesi = 0, non_verificati = 0;
    for (const kzero::Problem& p : problemi) {
        const DefinizioneControllo& d = definizione_controllo(p.check);
        if (!d.turni) continue;
        if (p.unverified || p.by_service_kind) ++non_verificati;
        else if (verificabile(d, p, classe_della_posizione(p.where, personali), in_trasportato(p.where, personali), v)) ++attesi;
    }
    if (!r.problemi_possibili_dei_turni) return "manca il conteggio dei problemi possibili";
    std::string male;
    if (mostrati != attesi) male += " mostrati " + std::to_string(mostrati) + " invece di " + std::to_string(attesi);
    if (r.problemi_possibili_dei_turni->first + r.problemi_possibili_dei_turni->second != non_verificati)
        male += " possibili " + std::to_string(r.problemi_possibili_dei_turni->first + r.problemi_possibili_dei_turni->second) + " invece di " +
                std::to_string(non_verificati);
    return male;
}

// K-017 aggiunta 1 (scelta dell'arbitro): nella costruzione con il sanitizer (KZERO_SANITIZER, che accende
// KZERO_PROVE_COL_SANITIZER in tests/CMakeLists.txt) la prova di un servizio fa solo il suo tipo e il tipo dopo il suo
// nell'elenco kTipi (dopo "altro" di nuovo "linea"): chi ha i soli dati personali fa lo stesso calcolo in ogni variante (il tipo
// non gli arriva) e il titolare usa il codice normale con il tipo noto, provato da tutte le altre prove. S-LIN-B610 e i casi
// mirati fanno tutti i tipi. Nella costruzione normale tutti i tipi per tutti.
#ifdef KZERO_PROVE_COL_SANITIZER
constexpr bool kColSanitizer = true;
#else
constexpr bool kColSanitizer = false;
#endif

std::vector<std::string> tipi_del_servizio(const std::string& servizio) {
    if (!kColSanitizer || servizio == "S-LIN-B610") return kTipi;
    const JsonDati s = JsonDati::parse(demo_in_chiaro().file.at("servizi.json"));
    for (const JsonDati& x : s.at("servizi"))
        if (x.at("codice") == servizio) {
            const auto suo = std::find(kTipi.begin(), kTipi.end(), x.at("tipo").get<std::string>());
            if (suo == kTipi.end()) break;
            const std::size_t i = static_cast<std::size_t>(suo - kTipi.begin());
            return {kTipi[i], kTipi[(i + 1) % kTipi.size()]};
        }
    ADD_FAILURE() << servizio << ": servizio o tipo che non e' nel demo";
    return kTipi;
}

EsitoDelPiano prova_del_piano(const std::string& servizio, const std::function<void(InMemoria&)>& modifica,
                              const std::vector<std::string>& tipi) {
    EsitoDelPiano e;
    std::map<std::string, std::string> prima;   // (a): l'uscita della prima variante, per uscita
    const std::vector<kzero::Day> giorni = {*kzero::day_from_text("2026-11-11"), *kzero::day_from_text("2027-07-07")};
    for (const std::string& tipo : tipi) {
        ++e.varianti;
        const std::string variante = servizio + " " + tipo;
        InMemoria chiaro = demo_con_il_tipo(servizio, tipo);
        if (modifica) modifica(chiaro);
        const DueLetture l = due_letture(chiaro);
        if (!l.titolare.forma_valida() || !l.personali.forma_valida()) {
            e.sbagliati += "\n  " + variante + ": errori di forma";
            continue;
        }
        // (b) anche per i controlli dei turni (punto 4: una regola sola con la giornata): ogni giorno di un problema mostrato a
        // chi ha i soli dati personali e' un problema del titolare; ogni problema del titolare e' mostrato o non verificato. E il
        // resoconto di kzero controlla segue la stessa regola.
        std::map<std::string, std::string> diversi;
        confronta_problemi(problemi_per_giorno(l.titolare, {true, false}), problemi_per_giorno(l.personali, {true, false}), diversi);
        for (const auto& [k, esempio] : diversi) e.sbagliati += "\n  " + variante + ", controlla: " + k + " es. " + esempio.substr(0, 200);
        const std::string resoconto = resoconto_dei_turni(l.personali);
        if (!resoconto.empty()) e.sbagliati += "\n  " + variante + ", resoconto di controlla:" + resoconto;
        // (a) Le uscite di chi ha i soli dati personali.
        for (const bool personali : {false, true})
            for (const Formato f : {Formato::Testo, Formato::Json}) {
                Parametri par;
                par.formato = f;
                par.includi_dati_personali = personali;
                const std::string come = std::string(personali ? " --includi-dati-personali" : "") + (f == Formato::Json ? " json" : " testo");
                std::vector<std::pair<std::string, Risultato>> uscite = {{"controlla" + come, esegui_su(l.personali, "controlla", par)}};
                for (const kzero::Day d : giorni) {
                    Parametri pg = par;
                    pg.data = d;
                    uscite.push_back({"giornata del " + kzero::text_from_day(d) + come, esegui_su(l.personali, "giornata", pg)});
                }
                for (const auto& [nome, r] : uscite) {
                    const auto [it, nuova] = prima.emplace(nome, r.uscita);
                    if (!nuova && it->second != r.uscita) e.fughe += "\n  " + variante + ", " + nome + ": " + prima_differenza(it->second, r.uscita);
                    if (f == Formato::Json && nome.rfind("giornata", 0) == 0 && r.codice == 0) {
                        const std::string m = totali_della_giornata(r.uscita);
                        if (!m.empty()) e.sbagliati += "\n  " + variante + ", " + nome + ": totali o turni sbagliati:" + m;
                    }
                }
            }
        // (b) I risultati certi, giorno per giorno, contro quelli del titolare.
        const Resoconto r = controlla_lettura(l.titolare, Visibilita{true, true});
        if (r.errori_nei_dati() > 0) {
            e.con_errori.push_back(tipo);
            continue;
        }
        const PianoVerificato t = piano_verificato(l.titolare.pacchetto), p = piano_verificato(l.personali.pacchetto);
        if (t.size() != p.size()) e.sbagliati += "\n  " + variante + ": turni diversi";
        for (const auto& [chiave, x] : p) {
            const auto it = t.find(chiave);
            if (it == t.end()) continue;
            const EsitoDelTurno& y = it->second;
            if (!y.persona_certa || !y.mezzo_certo || !y.a_bordo_certo) e.sbagliati += "\n  " + variante + ": il titolare ha un risultato non verificato";
            const bool certo = x.persona_certa && x.mezzo_certo && x.a_bordo_certo;
            (certo ? e.certi : e.non_verificati) += 1;
            const std::string dove = "\n  " + variante + ", " + kzero::text_from_day(chiave.first) + " " + chiave.second + ": ";
            if (x.persona_certa && x.persona != y.persona) e.sbagliati += dove + "persona " + x.persona + " invece di " + y.persona;
            if (x.mezzo_certo && x.mezzo != y.mezzo) e.sbagliati += dove + "mezzo " + x.mezzo + " invece di " + y.mezzo;
            if (x.a_bordo_certo && x.a_bordo != y.a_bordo) e.sbagliati += dove + "a bordo di " + x.a_bordo + " invece di " + y.a_bordo;
            if (e.sbagliati.size() > 4000) return e;
        }
    }
    return e;
}

// Tipi: tutti, oppure (prove dei singoli servizi) quelli di tipi_del_servizio. La prova scrive quali varianti ha fatto.
void controlla_il_piano(const std::string& servizio, const std::function<void(InMemoria&)>& modifica = {},
                        const std::vector<std::string>& tipi = kTipi) {
    const EsitoDelPiano e = prova_del_piano(servizio, modifica, tipi);
    std::string fatte, saltate;
    for (const std::string& t : tipi) fatte += " " + t;
    for (const std::string& t : e.con_errori) saltate += " " + t;
    std::cout << "[ " << servizio << " ] varianti: " << e.varianti << " (" << fatte.substr(1)
              << (tipi.size() < kTipi.size() ? "; costruzione con il sanitizer: il suo tipo e quello dopo" : "")
              << "); turni nei giorni del periodo: " << e.certi << " certi, " << e.non_verificati
              << " non verificati; saltate per (b), il titolare ha errori nei dati:" << (saltate.empty() ? std::string(" nessuna") : saltate)
              << std::endl;
    EXPECT_GE(tipi.size(), 2u);
    EXPECT_EQ(e.varianti, static_cast<int>(tipi.size()));
    EXPECT_TRUE(e.fughe.empty()) << "Uscite diverse tra le varianti per chi ha i soli dati personali:" << e.fughe;
    EXPECT_TRUE(e.sbagliati.empty()) << "Risultati certi diversi da quelli del titolare:" << e.sbagliati;
    EXPECT_LT(e.con_errori.size(), tipi.size()) << servizio << ": nessuna variante provata per (b)";
}

// La prova di un servizio del demo: con il sanitizer solo una parte delle varianti (tipi_del_servizio).
void controlla_il_piano_del_servizio(const std::string& servizio) { controlla_il_piano(servizio, {}, tipi_del_servizio(servizio)); }

}  // namespace

TEST(Unione, PianoSenzaParticolariScuolaAndataMattina) { controlla_il_piano_del_servizio("S-SCU-AM"); }
TEST(Unione, PianoSenzaParticolariScuolaRitornoMezzogiorno) { controlla_il_piano_del_servizio("S-SCU-RM"); }
TEST(Unione, PianoSenzaParticolariSuperiori) { controlla_il_piano_del_servizio("S-SUP-RM"); }
TEST(Unione, PianoSenzaParticolariCentroDiurno) { controlla_il_piano_del_servizio("S-VAL-3"); }
TEST(Unione, PianoSenzaParticolariAsilo) { controlla_il_piano_del_servizio("S-ASILO"); }
TEST(Unione, PianoSenzaParticolariLineaB610) { controlla_il_piano_del_servizio("S-LIN-B610"); }   // tutti i tipi, sempre
TEST(Unione, PianoSenzaParticolariCentroDiurnoGiovedi) { controlla_il_piano_del_servizio("S-VAL-4"); }
TEST(Unione, PianoSenzaParticolariLineaB620) { controlla_il_piano_del_servizio("S-LIN-B620"); }
TEST(Unione, PianoSenzaParticolariGita) { controlla_il_piano_del_servizio("S-GITA"); }
TEST(Unione, PianoSenzaParticolariMatrimonio) { controlla_il_piano_del_servizio("S-MATRIMONIO"); }
TEST(Unione, PianoSenzaParticolariNoleggioPrivato) { controlla_il_piano_del_servizio("S-PRIVATO"); }

// Due casi che nel demo non ci sono, con la stessa prova (sabotaggi del K-017).
// Il mezzo abituale segue chi fa il turno: T-SCUOLA-1 con il mezzo abituale di P-E e la sua autorizzazione del committente CVA
// scaduta (R-TN la chiede per i servizi per disabili; P-F e P-G la hanno valida, cosi' la variante "disabili" non ha errori):
// senza i dati particolari chi fa il turno non e' verificato, e quindi nemmeno il mezzo.
void mezzo_abituale_e_autorizzazione(InMemoria& m) {
    JsonDati t = JsonDati::parse(m.file.at("turni.json"));
    for (JsonDati& x : t.at("turni"))
        if (x.at("codice") == "T-SCUOLA-1") x["mezzo"] = {{"modo", "abituale"}};
    m.file["turni.json"] = t.dump(2);
    JsonDati p = JsonDati::parse(m.file.at("persone.json"));
    for (JsonDati& x : p.at("persone")) {
        if (x.at("codice") == "P-E") x.at("autorizzazioni")[0]["scadenza"] = "2026-10-01";
        if (x.at("codice") == "P-F" || x.at("codice") == "P-G")
            x["autorizzazioni"] = JsonDati::array({{{"committente", "CVA"}, {"riferimento", "Cartellino di prova (inventato)"}, {"scadenza", "2027-08-31"}}});
    }
    m.file["persone.json"] = p.dump(2);
}

TEST(Unione, PianoSenzaParticolariMezzoAbituale) {
    controlla_il_piano("S-SCU-AM", mezzo_abituale_e_autorizzazione);
    InMemoria m = demo_in_chiaro();
    mezzo_abituale_e_autorizzazione(m);
    const DueLetture l = due_letture(m);
    int tutti_e_due = 0;
    for (const auto& [k, x] : piano_verificato(l.personali.pacchetto))
        tutti_e_due += k.second == "T-SCUOLA-1" && !x.persona_certa && !x.mezzo_certo && x.mezzo == "ALFA-01" ? 1 : 0;
    EXPECT_GT(tutti_e_due, 100);   // i giorni di scuola dal 2026-10-01
}

// Una sovrapposizione con un turno non verificato: il 2027-07-07 ALFA-05 anche su T-VAL-3 (assegnazione del singolo giorno, certa);
// su T-PRIMO non e' verificato (come linea si', come NCC o "altro" no): la sovrapposizione dei mezzi (K-CTR-064) non e' verificata.
// Senza il blocco della corsa del centro diurno su ALFA-03 (sarebbe un errore in ogni variante: nessuna da provare per (b)).
void alfa05_su_tdis(InMemoria& m) {
    JsonDati a = JsonDati::parse(m.file.at("assegnazioni.json"));
    a.at("assegnazioni").push_back({{"data", "2027-07-07"}, {"turno", "T-VAL-3"}, {"mezzo", "ALFA-05"}});
    m.file["assegnazioni.json"] = a.dump(2);
    JsonDati b = JsonDati::parse(m.file.at("blocchi.json"));
    JsonDati tenuti = JsonDati::array();
    for (const JsonDati& x : b.at("blocchi"))
        if (x.at("codice") != "B-VAL-3") tenuti.push_back(x);
    b["blocchi"] = tenuti;
    m.file["blocchi.json"] = b.dump(2);
}

TEST(Unione, PianoSenzaParticolariSovrapposizione) {
    controlla_il_piano("S-LIN-B610", alfa05_su_tdis);
    InMemoria m = demo_in_chiaro();
    alfa05_su_tdis(m);
    const DueLetture l = due_letture(m);
    const ProblemiPerGiorno p = problemi_per_giorno(l.personali, {true, false});
    std::string trovati;
    for (const std::string& k : p.non_verificati)
        if (k.rfind("K-CTR-064", 0) == 0) trovati += " [" + k + "]";
    for (const std::string& k : p.mostrati)
        if (k.rfind("K-CTR-064", 0) == 0) trovati += " mostrato [" + k + "]";
    EXPECT_TRUE(p.non_verificati.count("K-CTR-064 turno=T-VAL-3 mezzo=ALFA-05 2027-07-07"))
        << "la sovrapposizione non e' tra i non verificati:" << trovati;
}

// K-017 aggiunta 1: un turno da assistente e uno da secondo autista a bordo di un mezzo non verificato (nel demo non succede:
// T-B-ACCOMP e' sempre a bordo di BETA-01, certo, e un secondo autista non c'e').
// La sonda dell'arbitro: BETA-01 (uso NCC) ha un'autorizzazione all'uso LINEA scaduta il 2026-10-31. Se S-ASILO e' di linea BETA-01
// non puo' fare T-B-ASILO (un fatto su un turno ricorrente, non un errore nei dati: l'autorizzazione c'e') e T-B-ACCOMP non e' a
// bordo di nessun mezzo; con il suo tipo (scolastico) T-B-ACCOMP e' a bordo di BETA-01. Senza i dati particolari non si sa.
void beta01_linea_scaduta(InMemoria& m) {
    JsonDati me = JsonDati::parse(m.file.at("mezzi.json"));
    for (JsonDati& v : me.at("mezzi"))
        if (v.at("codice") == "BETA-01")
            v["autorizzazioni_uso"] = JsonDati::array({{{"uso", "LINEA"},
                                                         {"ente", "Motorizzazione civile di Valfonda (inventato)"},
                                                         {"riferimento", "Autorizzazione di prova n. 1/2026 (inventata)"},
                                                         {"dal", "2026-09-01"},
                                                         {"al", "2026-10-31"}}});
    m.file["mezzi.json"] = me.dump(2);
}

// Il secondo autista: in piu' T-B-SECONDO sulla corsa dell'asilo (come T-B-ACCOMP), fatto per servizio fisso da P-B5, con la
// patente D scaduta il 2026-10-31 (tutto inventato). L'abilitazione si guarda su ogni mezzo possibile: a bordo di BETA-01 (M2, 19
// posti: patente D) il turno e' scoperto, senza mezzo no.
void secondo_autista_su_beta01(InMemoria& m) {
    beta01_linea_scaduta(m);
    JsonDati p = JsonDati::parse(m.file.at("persone.json"));
    p.at("persone").push_back({{"codice", "P-B5"},
                               {"azienda", "BETA"},
                               {"ruoli", {"autista"}},
                               {"nome", "Conti Paolo"},
                               {"presa_servizio", "F-SORGENTA"},
                               {"rapporto", {{"tipo", "dipendente_part_time"}}},
                               {"abilitazioni", JsonDati::array({{{"tipo", "B"}},
                                                                 {{"tipo", "D"}, {"scadenza", "2026-10-31"}},
                                                                 {{"tipo", "CQC-P"}, {"scadenza", "2029-12-31"}}})}});
    m.file["persone.json"] = p.dump(2);
    JsonDati t = JsonDati::parse(m.file.at("turni.json"));
    t.at("turni").push_back({{"codice", "T-B-SECONDO"},
                             {"nome", "Secondo autista dell'asilo"},
                             {"azienda", "BETA"},
                             {"ruolo", "secondo_autista"},
                             {"calendario", "CAL-INFANZIA"},
                             {"mezzo", {{"modo", "nessuno"}}},
                             {"inizio", "F-SORGENTA"},
                             {"fine", "L-INFANZIA"},
                             {"elementi", JsonDati::array({{{"corsa", "C-ASILO-1"}, {"da", {{"luogo", "F-SORGENTA"}}}}})}});
    m.file["turni.json"] = t.dump(2);
    JsonDati f = JsonDati::parse(m.file.at("servizi_fissi.json"));
    f.at("servizi_fissi").push_back({{"codice", "SF-B-SECONDO"}, {"turno", "T-B-SECONDO"}, {"persona", "P-B5"}, {"calendario", "CAL-INFANZIA"}});
    m.file["servizi_fissi.json"] = f.dump(2);
}

// Un caso della sonda il 2026-11-20, con S-ASILO di un tipo: le uscite di kzero giornata di chi ha i soli dati personali, il piano
// di quel giorno per lui e per il titolare, gli errori nei dati del titolare.
struct CasoABordo {
    std::map<std::string, std::string> uscite;   // "testo", "json", con "--includi-dati-personali" davanti se ci sono
    std::map<std::string, EsitoDelTurno> personali, titolare;
    int errori_del_titolare = 0;
};

CasoABordo caso_a_bordo(const std::string& tipo, const std::function<void(InMemoria&)>& modifica) {
    InMemoria m = demo_con_il_tipo("S-ASILO", tipo);
    modifica(m);
    const DueLetture l = due_letture(m);
    CasoABordo c;
    const kzero::Day d = *kzero::day_from_text("2026-11-20");
    for (const bool personali : {false, true})
        for (const Formato f : {Formato::Testo, Formato::Json}) {
            Parametri par;
            par.formato = f;
            par.data = d;
            par.includi_dati_personali = personali;
            const Risultato r = esegui_su(l.personali, "giornata", par);
            EXPECT_EQ(r.codice, 0) << tipo << ": " << r.uscita;
            c.uscite[std::string(personali ? "--includi-dati-personali " : "") + (f == Formato::Json ? "json" : "testo")] = r.uscita;
        }
    for (const auto& [k, x] : piano_verificato(l.personali.pacchetto, d)) c.personali[k.second] = x;
    for (const auto& [k, x] : piano_verificato(l.titolare.pacchetto, d)) c.titolare[k.second] = x;
    c.errori_del_titolare = controlla_lettura(l.titolare, Visibilita{true, true}).errori_nei_dati();
    return c;
}

// Il pezzo di una giornata in testo che parla di un turno.
std::string blocco_del_turno(const std::string& testo, const std::string& turno) {
    const std::size_t inizio = testo.find("\n" + turno + " \"");
    if (inizio == std::string::npos) return "";
    return testo.substr(inizio, testo.find("\nT-", inizio + 1) - inizio);
}

std::map<std::string, JsonDati> turni_della_giornata(const std::string& uscita) {
    std::map<std::string, JsonDati> out;
    const JsonDati j = JsonDati::parse(uscita);   // tenuto in vita: il ciclo scorre un suo pezzo
    for (const JsonDati& t : j.at("turni")) out[t.at("codice").get<std::string>()] = t;
    return out;
}

// La parte comune delle due prove: chi ha i soli dati personali vede le stesse uscite con S-ASILO scolastico e di linea; T-B-ASILO
// ha il mezzo non verificato (previsto BETA-01), il turno a bordo il mezzo a bordo non verificato (previsto BETA-01); il titolare
// non ha errori nei dati e il suo piano e' tutto certo: con S-ASILO scolastico T-B-ASILO ha BETA-01 e il turno e' a bordo di
// BETA-01, di linea T-B-ASILO e' senza mezzo e il turno non e' a bordo di nessun mezzo.
void controlla_la_sonda(const CasoABordo& scolastico, const CasoABordo& linea, const std::string& a_bordo) {
    for (const auto& [nome, uscita] : scolastico.uscite)
        EXPECT_EQ(uscita, linea.uscite.at(nome)) << nome << ": " << prima_differenza(uscita, linea.uscite.at(nome));
    const std::string& testo = scolastico.uscite.at("testo");
    EXPECT_NE(blocco_del_turno(testo, "T-B-ASILO").find("Mezzo: non verificato - previsto BETA-01"), std::string::npos) << testo;
    EXPECT_NE(blocco_del_turno(testo, a_bordo).find("A bordo del mezzo: non verificato - previsto BETA-01"), std::string::npos) << testo;
    const std::string& json = scolastico.uscite.at("json");
    EXPECT_EQ(totali_della_giornata(json), "");
    const std::map<std::string, JsonDati> turni = turni_della_giornata(json);
    const JsonDati& asilo = turni.at("T-B-ASILO");
    EXPECT_EQ(asilo.at("non_verificato").at("mezzo"), true);
    EXPECT_TRUE(asilo.at("mezzo").is_null());
    EXPECT_TRUE(asilo.at("senza_mezzo").is_null());
    EXPECT_EQ(asilo.at("mezzo_previsto").at("codice"), "BETA-01");
    const JsonDati& bordo = turni.at(a_bordo);
    EXPECT_EQ(bordo.at("non_verificato").at("a_bordo"), true);
    EXPECT_TRUE(bordo.at("a_bordo_di").is_null());
    EXPECT_EQ(bordo.at("a_bordo_previsto").at("codice"), "BETA-01");
    EXPECT_FALSE(scolastico.personali.at(a_bordo).a_bordo_certo);
    EXPECT_EQ(scolastico.personali.at(a_bordo).a_bordo, "BETA-01");
    for (const CasoABordo* c : {&scolastico, &linea}) {
        EXPECT_EQ(c->errori_del_titolare, 0);
        for (const auto& [turno, x] : c->titolare)
            EXPECT_TRUE(x.persona_certa && x.mezzo_certo && x.a_bordo_certo) << turno;
    }
    EXPECT_EQ(scolastico.titolare.at("T-B-ASILO").mezzo, "BETA-01");
    EXPECT_EQ(scolastico.titolare.at(a_bordo).a_bordo, "BETA-01");
    EXPECT_EQ(linea.titolare.at("T-B-ASILO").mezzo, "-");
    EXPECT_EQ(linea.titolare.at(a_bordo).a_bordo, "-");
}

TEST(Unione, PianoSenzaParticolariMezzoABordo) {
    controlla_il_piano("S-ASILO", beta01_linea_scaduta);
    controlla_la_sonda(caso_a_bordo("scolastico", beta01_linea_scaduta), caso_a_bordo("linea", beta01_linea_scaduta), "T-B-ACCOMP");
}

// Il secondo autista a bordo di un mezzo non verificato, con l'abilitazione per quel mezzo scaduta: per chi ha i soli dati personali
// la persona non e' verificata (prevista P-B5); per il titolare dipende dal tipo vero: con S-ASILO scolastico il turno e' scoperto,
// di linea lo fa P-B5.
TEST(Unione, PianoSenzaParticolariSecondoAutista) {
    controlla_il_piano("S-ASILO", secondo_autista_su_beta01);
    const CasoABordo scolastico = caso_a_bordo("scolastico", secondo_autista_su_beta01), linea = caso_a_bordo("linea", secondo_autista_su_beta01);
    controlla_la_sonda(scolastico, linea, "T-B-SECONDO");
    const EsitoDelTurno& p = scolastico.personali.at("T-B-SECONDO");
    EXPECT_FALSE(p.persona_certa);
    EXPECT_EQ(p.persona, "P-B5");
    EXPECT_NE(blocco_del_turno(scolastico.uscite.at("testo"), "T-B-SECONDO").find("Persona: non verificata - prevista P-B5"), std::string::npos)
        << scolastico.uscite.at("testo");
    const JsonDati secondo = turni_della_giornata(scolastico.uscite.at("json")).at("T-B-SECONDO");
    EXPECT_EQ(secondo.at("non_verificato").at("persona"), true);
    EXPECT_TRUE(secondo.at("persona").is_null());
    EXPECT_TRUE(secondo.at("scoperto").is_null());
    EXPECT_EQ(secondo.at("persona_prevista").at("codice"), "P-B5");
    EXPECT_EQ(scolastico.titolare.at("T-B-SECONDO").persona, "-");   // scoperto: la patente D per BETA-01 e' scaduta
    EXPECT_EQ(linea.titolare.at("T-B-SECONDO").persona, "P-B5");      // nessun mezzo: niente da guidare
}

// Le varianti delle prove dei singoli servizi: nella costruzione normale tutti i tipi; con il sanitizer il suo tipo e quello dopo,
// S-LIN-B610 tutti.
TEST(Unione, PianoSenzaParticolariVariantiDelSanitizer) {
    const JsonDati s = JsonDati::parse(demo_in_chiaro().file.at("servizi.json"));
    for (const JsonDati& x : s.at("servizi")) {
        const std::string servizio = x.at("codice").get<std::string>(), suo = x.at("tipo").get<std::string>();
        const std::vector<std::string> tipi = tipi_del_servizio(servizio);
        std::cout << "[ " << servizio << " ] " << (kColSanitizer ? "costruzione con il sanitizer" : "costruzione normale") << ":";
        for (const std::string& t : tipi) std::cout << " " << t;
        std::cout << std::endl;
        if (!kColSanitizer || servizio == "S-LIN-B610") {
            EXPECT_EQ(tipi, kTipi) << servizio;
            continue;
        }
        ASSERT_EQ(tipi.size(), 2u) << servizio;
        EXPECT_EQ(tipi[0], suo) << servizio;
        EXPECT_NE(tipi[1], suo) << servizio;
    }
}

// Ogni servizio del demo ha la sua prova qui sopra (un servizio nuovo nel demo va aggiunto).
TEST(Unione, PianoSenzaParticolariTuttiIServizi) {
    const Lettura l = leggi_pacchetto(demo_in_chiaro());
    std::set<std::string> servizi;
    for (const kzero::Service& s : l.pacchetto.services) servizi.insert(s.code);
    EXPECT_EQ(servizi, (std::set<std::string>{"S-SCU-AM", "S-SCU-RM", "S-SUP-RM", "S-VAL-3", "S-ASILO", "S-LIN-B610", "S-VAL-4", "S-LIN-B620",
                                              "S-GITA", "S-MATRIMONIO", "S-PRIVATO"}));
}

// Per chi non puo' leggerlo il tipo dei servizi e dei gruppi non e' noto (mai "altro"); per chi puo', sempre noto. I tipi possibili
// sono tutti quelli dello schema dei servizi.
TEST(Unione, TipoNonNotoMaiAltro) {
    const DueLetture l = due_letture(demo_in_chiaro());
    ASSERT_TRUE(l.titolare.forma_valida() && l.personali.forma_valida());
    for (const kzero::Service& s : l.personali.pacchetto.services) {
        EXPECT_FALSE(s.kind.known()) << s.code;
        EXPECT_THROW((void)s.kind.value(), std::logic_error) << s.code;
        EXPECT_EQ(kzero::possible_kinds(s.kind).size(), 5u);
        for (const kzero::PassengerGroup& g : s.groups) EXPECT_FALSE(g.type.known()) << g.code;
    }
    for (const kzero::Service& s : l.titolare.pacchetto.services) {
        EXPECT_TRUE(s.kind.known()) << s.code;
        for (const kzero::PassengerGroup& g : s.groups) EXPECT_TRUE(g.type.known()) << g.code;
    }
    // La categoria della corsa nasce dai tipi: per chi non li legge non e' nota (tranne il promiscuo di piu' servizi).
    const kzero::Index idx(l.personali.pacchetto);
    for (const kzero::Trip& t : l.personali.pacchetto.trips)
        EXPECT_EQ(idx.category(t).known(), t.services.size() > 1) << t.code;
    // I tipi possibili sono quelli dello schema dei servizi (versione di oggi).
    const JsonDati& schema = *SchemiDati::incorporati().schema("servizi", 3);
    std::set<std::string> dello_schema, del_programma;
    const std::function<void(const JsonDati&)> cerca = [&](const JsonDati& n) {
        if (n.is_object()) {
            if (n.contains("properties") && n.at("properties").contains("tipo") && n.at("properties").contains("liberta_oraria"))
                for (const auto& v : n.at("properties").at("tipo").at("enum")) dello_schema.insert(v.get<std::string>());
            for (const auto& [k, v] : n.items()) cerca(v);
        } else if (n.is_array()) {
            for (const auto& v : n) cerca(v);
        }
    };
    cerca(schema);
    for (const kzero::ServiceKind k : kzero::kServiceKinds) del_programma.insert(nome_tipo_servizio(k));
    EXPECT_FALSE(dello_schema.empty());
    EXPECT_EQ(dello_schema, del_programma);
}

// Il caso del mandato: il demo chiuso, il 2027-07-07, per chi ha i soli dati personali. Prima: "9 turni (nessuno scoperto, 3 senza
// mezzo), 4 mezzi", con tre TURNO SENZA MEZZO su ALFA-05 che non esistono (il tipo che mancava era diventato "altro", che chiede
// l'uso NCC, scaduto il 2027-06-30). Ora i tre turni con ALFA-05 non sono verificati (il mezzo, e per T-SECONDO anche la persona:
// la CQC-P di P-C e' scaduta e conta solo se il mezzo c'e'); nessun turno senza mezzo o scoperto inventato. Il titolare resta
// com'era: 1 scoperto (T-SECONDO), nessuno senza mezzo, 5 mezzi.
TEST(Unione, DemoChiusoLuglio2027SoloPersonali) {
    const DueLetture l = due_letture(demo_in_chiaro());
    Parametri par;
    par.formato = Formato::Json;
    par.data = *kzero::day_from_text("2027-07-07");
    const Risultato r = esegui_su(l.personali, "giornata", par);
    ASSERT_EQ(r.codice, 0) << r.uscita;
    const JsonDati j = JsonDati::parse(r.uscita);
    EXPECT_EQ(j.at("totali").at("turni"), 9);
    EXPECT_EQ(j.at("totali").at("scoperti"), 0);
    EXPECT_EQ(j.at("totali").at("senza_mezzo"), 0);
    EXPECT_EQ(j.at("totali").at("non_verificati"), 3);
    EXPECT_EQ(j.at("totali").at("persone"), 8);
    EXPECT_EQ(j.at("totali").at("mezzi"), 4);
    EXPECT_EQ(totali_della_giornata(r.uscita), "");
    std::map<std::string, JsonDati> turni;
    for (const JsonDati& t : j.at("turni")) turni[t.at("codice").get<std::string>()] = t;
    for (const char* t : {"T-PRIMO", "T-SECONDO", "T-NOTTE"}) {
        const JsonDati& x = turni.at(t);
        EXPECT_EQ(x.at("non_verificato").at("mezzo"), true) << t;
        EXPECT_TRUE(x.at("mezzo").is_null()) << t;
        EXPECT_TRUE(x.at("senza_mezzo").is_null()) << t;
        EXPECT_EQ(x.at("mezzo_previsto").at("codice"), "ALFA-05") << t;
        EXPECT_EQ(x.at("non_verificato").at("motivo"), "dipende dal tipo di servizio (dato particolare)") << t;
    }
    EXPECT_EQ(turni.at("T-PRIMO").at("persona").at("codice"), "P-B");
    EXPECT_EQ(turni.at("T-NOTTE").at("persona").at("codice"), "P-NUOVO");
    EXPECT_EQ(turni.at("T-SECONDO").at("non_verificato").at("persona"), true);
    EXPECT_TRUE(turni.at("T-SECONDO").at("scoperto").is_null());
    EXPECT_EQ(turni.at("T-SECONDO").at("persona_prevista").at("codice"), "P-C");
    for (const auto& [codice, x] : turni) {
        if (codice != "T-PRIMO" && codice != "T-SECONDO" && codice != "T-NOTTE") {
            EXPECT_TRUE(x.at("non_verificato").is_null()) << codice;
        }
    }
    EXPECT_EQ(j.at("non_verificato").size(), 1u);
    EXPECT_EQ(j.at("non_verificato")[0].at("turni"), 3);
    // Il testo dice lo stesso.
    par.formato = Formato::Testo;
    const std::string testo = esegui_su(l.personali, "giornata", par).uscita;
    EXPECT_NE(testo.find("Totali: 9 turni (nessuno scoperto, nessuno senza mezzo, 3 non verificati), 8 persone, 4 mezzi;"), std::string::npos);
    EXPECT_NE(testo.find("Mezzo: non verificato - previsto ALFA-05"), std::string::npos);
    EXPECT_NE(testo.find("Persona: non verificata - prevista P-C"), std::string::npos);
    EXPECT_EQ(testo.find("SENZA MEZZO"), std::string::npos);
    EXPECT_EQ(testo.find("SCOPERTO"), std::string::npos);
    // Il titolare, senza e con i dati particolari, come prima.
    for (const bool particolari : {false, true}) {
        Parametri pt;
        pt.formato = Formato::Json;
        pt.data = par.data;
        pt.includi_dati_particolari = particolari;
        const JsonDati t = JsonDati::parse(esegui_su(l.titolare, "giornata", pt).uscita);
        EXPECT_EQ(t.at("totali").at("scoperti"), 1);
        EXPECT_EQ(t.at("totali").at("senza_mezzo"), 0);
        EXPECT_EQ(t.at("totali").at("non_verificati"), 0);
        EXPECT_EQ(t.at("totali").at("mezzi"), 5);
        for (const JsonDati& x : t.at("turni")) EXPECT_TRUE(x.at("non_verificato").is_null());
    }
}

// K-017 aggiunta 1: i problemi dei turni che dipendono dal tipo, per chi ha i soli dati personali, sono problemi possibili (con i
// tipi veri anche nessuno), mai errori dei dati. La riga li dice possibili (mai "fino a N") e c'e' sempre, anche con zero; con
// solo problemi possibili e nessuno certo il resoconto scrive "Nessun problema certo.".
TEST(Unione, ProblemiPossibiliDeiTurni) {
    const auto controlla_personali = [](const InMemoria& m, Formato f) {
        const DueLetture l = due_letture(m);
        Parametri par;
        par.formato = f;
        return esegui_su(l.personali, "controlla", par).uscita;
    };
    // Il demo: problemi certi e 25 possibili.
    const std::string demo = controlla_personali(demo_in_chiaro(), Formato::Testo);
    EXPECT_NE(demo.find("Controlli dei turni: si vedono i problemi certi. Ci sono anche problemi possibili (20 errori possibili e 5 avvisi "
                        "possibili): dipendono dal tipo di servizio (dato particolare, che l'utente non puo' aprire) e possono esserci "
                        "o no; con i tipi veri anche nessuno."),
              std::string::npos)
        << demo;
    EXPECT_EQ(demo.find("Nessun problema"), std::string::npos);
    const std::size_t riga = demo.find("Controlli dei turni:");
    ASSERT_NE(riga, std::string::npos);
    EXPECT_EQ(demo.substr(riga, demo.find('\n', riga) - riga).find("fino a"), std::string::npos);   // mai un massimo
    const JsonDati j = JsonDati::parse(controlla_personali(demo_in_chiaro(), Formato::Json));
    EXPECT_EQ(j.at("problemi_possibili_dei_turni"), (JsonDati{{"errori", 20}, {"avvisi", 5}}));
    EXPECT_EQ(j.at("riepilogo").at("errori"), 0);
    // Senza i problemi certi che vede chi ha i soli dati personali: "Nessun problema certo." e la riga dei possibili.
    InMemoria solo_possibili = demo_in_chiaro();
    {
        JsonDati a = JsonDati::parse(solo_possibili.file.at("aziende.json"));
        a.at("aziende")[0].at("rientro")["fermo_minimo_minuti"] = 31;                      // K-CTR-105
        a.at("aziende")[0].at("impostazioni")["abbinamento_autista_mezzo"] = "nessuno";   // K-CTR-082
        solo_possibili.file["aziende.json"] = a.dump(2);
        JsonDati l = JsonDati::parse(solo_possibili.file.at("luoghi.json"));
        l.at("luoghi")[17].at("trasbordo").erase("a_voce");                                 // K-CTR-043
        l.at("luoghi")[17].at("trasbordo")["documento"] = "Autorizzazione scritta di prova (inventata)";
        solo_possibili.file["luoghi.json"] = l.dump(2);
        JsonDati pe = JsonDati::parse(solo_possibili.file.at("persone.json"));
        for (JsonDati& ab : pe.at("persone")[2].at("abilitazioni"))
            if (ab.contains("scadenza")) ab["scadenza"] = "2030-01-15";                    // K-CTR-050 di P-C
        solo_possibili.file["persone.json"] = pe.dump(2);
        JsonDati me = JsonDati::parse(solo_possibili.file.at("mezzi.json"));
        for (JsonDati& v : me.at("mezzi"))
            if (v.contains("autorizzazioni_uso"))
                for (JsonDati& u : v.at("autorizzazioni_uso")) u["al"] = "2027-09-30";      // K-CTR-050 di ALFA-05
        solo_possibili.file["mezzi.json"] = me.dump(2);
        JsonDati as = JsonDati::parse(solo_possibili.file.at("assenze.json"));
        JsonDati tenute = JsonDati::array();
        for (const JsonDati& x : as.at("assenze"))
            if (x.at("persona") != "P-B") tenute.push_back(x);                              // K-CTR-078 di T-PRIMO
        as["assenze"] = tenute;
        solo_possibili.file["assenze.json"] = as.dump(2);
        JsonDati bl = JsonDati::parse(solo_possibili.file.at("blocchi.json"));
        bl.at("blocchi")[0].erase("nota");                                                    // K-CTR-137 (K-018)
        solo_possibili.file["blocchi.json"] = bl.dump(2);
    }
    const std::string testo = controlla_personali(solo_possibili, Formato::Testo);
    EXPECT_NE(testo.find("\nNessun problema certo.\n"), std::string::npos) << testo;
    EXPECT_EQ(testo.find("\nNessun problema.\n"), std::string::npos);
    EXPECT_NE(testo.find("Ci sono anche problemi possibili ("), std::string::npos);
    EXPECT_NE(testo.find("; 0 errori, 0 avvisi."), std::string::npos) << testo;
    // Senza requisiti del tipo: nessun problema possibile, con una frase chiara (la riga c'e' sempre).
    const std::string zero = controlla_personali(senza_requisiti_del_tipo(demo_in_chiaro()), Formato::Testo);
    EXPECT_NE(zero.find("Controlli dei turni: si vedono i problemi certi; nessun problema possibile (nessun loro risultato dipende dal "
                        "tipo di servizio, dato particolare)."),
              std::string::npos)
        << zero;
    EXPECT_EQ(JsonDati::parse(controlla_personali(senza_requisiti_del_tipo(demo_in_chiaro()), Formato::Json)).at("problemi_possibili_dei_turni"),
              (JsonDati{{"errori", 0}, {"avvisi", 0}}));
}

// Il calcolo non legge il tipo in nessun modo: ne' dai codici esterni dei servizi ne' dai loro nomi. Cambiarli non cambia cosa e'
// certo e cosa non e' verificato per chi ha i soli dati personali (nel demo i codici esterni dicono "linea", "servizio", "scheda").
TEST(Unione, PianoSenzaParticolariNonLeggeCodiciEsterniNeNomi) {
    const InMemoria base = demo_in_chiaro();
    InMemoria cambiato = base;
    JsonDati s = JsonDati::parse(cambiato.file.at("servizi.json"));
    int n = 0;
    for (JsonDati& x : s.at("servizi")) {
        x.erase("codici_esterni");
        x["nome"] = "Servizio " + std::to_string(++n);
    }
    cambiato.file["servizi.json"] = s.dump(2);
    const DueLetture a = due_letture(base), b = due_letture(cambiato);
    ASSERT_TRUE(a.personali.forma_valida() && b.personali.forma_valida());
    const PianoVerificato pa = piano_verificato(a.personali.pacchetto), pb = piano_verificato(b.personali.pacchetto);
    int non_verificati = 0;
    for (const auto& [k, x] : pa) non_verificati += x.persona_certa && x.mezzo_certo && x.a_bordo_certo ? 0 : 1;
    EXPECT_GT(non_verificati, 0);
    ASSERT_EQ(pa.size(), pb.size());
    for (const auto& [k, x] : pa) {
        const EsitoDelTurno& y = pb.at(k);
        EXPECT_TRUE(x.persona == y.persona && x.mezzo == y.mezzo && x.a_bordo == y.a_bordo && x.persona_certa == y.persona_certa &&
                    x.mezzo_certo == y.mezzo_certo && x.a_bordo_certo == y.a_bordo_certo)
            << kzero::text_from_day(k.first) << " " << k.second;
    }
    const Resoconto ra = controlla_lettura(a.personali, Visibilita{}), rb = controlla_lettura(b.personali, Visibilita{});
    ASSERT_TRUE(ra.problemi_possibili_dei_turni && rb.problemi_possibili_dei_turni);
    EXPECT_EQ(*ra.problemi_possibili_dei_turni, *rb.problemi_possibili_dei_turni);
    EXPECT_EQ(ra.avvisi, rb.avvisi);
    EXPECT_EQ(ra.errori, rb.errori);
}
