// K-Zero - prove dei controlli delle linee (K-045, punto 3): ogni variante di K-CTR-251, 253 e 254 (K-CTR-252 e K-CTR-015 in test_linee.cpp),
// un problema solo per ogni fatto, il tipo del servizio che linee.json non fa mai conoscere, i comandi delle schede che non toccano gli elementi
// delle linee. Dati inventati.
#include <gtest/gtest.h>

#include "ditta_prove.hpp"
#include "linee_prove.hpp"
#include "posti_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

// Il demo con il lotto LOTTO-A, le due linee e le due corse (linee_prove.hpp), scritti con i comandi.
const PacchettoInMemoria& due() {
    static const PacchettoInMemoria m = con_due_linee(pacchetto_demo());
    return m;
}
PacchettoInMemoria con(const std::string& file, const std::function<void(JsonDati&)>& f) {
    PacchettoInMemoria m = due();
    cambia(m, file, f);
    return m;
}
// I problemi delle linee: "K-CTR-251 v0 x2; K-CTR-254 v3 x1".
std::string delle_linee(const PacchettoInMemoria& m) {
    std::string t;
    const Controllo c = controlla(m);
    for (const auto& [k, n] : c.codici)
        if (k.rfind("K-CTR-25", 0) == 0 && k.substr(0, 9) != "K-CTR-250") t += (t.empty() ? "" : "; ") + k + " x" + std::to_string(n);
    return t;
}
JsonDati& versione_json(JsonDati& d, std::size_t corsa, std::size_t v = 0) { return d["corse"][corsa]["versioni"][v]; }

// --- K-CTR-251: gli elementi cambiati a mano ------------------------------------------------------------------------------------------------

TEST(LineeControlli, NienteDaDireSuQuelloCheScrivonoIComandi) {
    EXPECT_EQ(delle_linee(due()), "");
    EXPECT_EQ(controlla(due()).errori_nei_dati, 0) << controlla(due()).testo();
}

// Variante 0: un campo diverso, detto per nome; e' un avviso, la giornata non si ferma.
TEST(LineeControlli, UnElementoCambiatoAMano) {
    const auto prova = [](const char* file, const char* elenco, const char* codice, const char* campo, const std::function<void(JsonDati&)>& f) {
        const PacchettoInMemoria m = con(file, [&](JsonDati& d) { f(per_codice_json(d[elenco], codice)); });
        const Controllo c = controlla(m);
        EXPECT_EQ(delle_linee(m), "K-CTR-251 v0 x1") << codice << "\n" << c.testo();
        EXPECT_TRUE(contiene(c.testo(), std::string(codice)) && contiene(c.testo(), "e' diverso il campo \"" + std::string(campo) + "\"")) << c.testo();
        EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    };
    prova("corse.json", "corse", "C-CL-000001", "passaggi", [](JsonDati& x) { x["passaggi"][0]["orario"] = "06:01"; });
    prova("corse.json", "corse", "C-CL-000002", "passaggi", [](JsonDati& x) { x["passaggi"][1]["km"]["pieni"] = 7.5; });
    prova("corse.json", "corse", "C-CL-000001", "nome", [](JsonDati& x) { x["nome"] = "Un altro nome"; });
    prova("corse.json", "corse", "C-CL-000001", "km_totali", [](JsonDati& x) { x.erase("km_totali"); });
    prova("corse.json", "corse", "C-CL-000002", "servizi", [](JsonDati& x) { x["servizi"] = {"S-LN-000002"}; });
    prova("corse.json", "corse", "C-CL-000001", "nota", [](JsonDati& x) { x["nota"] = "Aspettare."; });
    prova("servizi.json", "servizi", "S-LN-000001", "nome", [](JsonDati& x) { x["nome"] = "Un altro nome"; });
    prova("servizi.json", "servizi", "S-LN-000001", "codici_esterni", [](JsonDati& x) { x.erase("codici_esterni"); });
    prova("servizi.json", "servizi", "S-LN-000001", "gruppo", [](JsonDati& x) { x["domanda"]["gruppi"][0]["fermate"].erase(0); });
    prova("calendari.json", "calendari", "CAL-CL-000001", "giorni", [](JsonDati& x) { x["giorni"].push_back("sabato"); });
    prova("calendari.json", "calendari", "CAL-CL-000001", "al", [](JsonDati& x) { x["al"] = "2027-06-04"; });
    prova("calendari.json", "calendari", "CAL-CL-000001", "date_tolte", [](JsonDati& x) { x["date_tolte"] = {"2026-12-24"}; });
    prova("calendari.json", "calendari", "CAL-LN-000001", "aggiunge", [](JsonDati& x) { x["aggiunge"]["calendari"] = {"CAL-CL-000001"}; });
}
// Quello che il registro non conosce si puo' scrivere a mano (P6): nessun avviso. Anche il tipo, che e' un limite scritto nel DIARIO.
TEST(LineeControlli, QuelloCheIlRegistroNonConosceNonEUnProblema) {
    EXPECT_EQ(delle_linee(con("servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["regole"] = {{"posti_minimi", 20}}; })), "");
    EXPECT_EQ(delle_linee(con("servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["competenze_richieste"] = {"LINEA-B610"}; })), "");
    EXPECT_EQ(delle_linee(con("servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["tipo"] = "ncc"; })), "");
}
// Variante 1: l'elemento non c'e' piu'. Variante 2: il servizio fuori dal gruppo del suo lotto. Variante 3: il gruppo diverso dal lotto.
TEST(LineeControlli, UnElementoCheMancaEIlLotto) {
    PacchettoInMemoria m = con("corse.json", [](JsonDati& d) {
        for (std::size_t i = 0; i < d["corse"].size(); ++i)
            if (d["corse"][i]["codice"] == "C-CL-000001") return d["corse"].erase(i);
    });
    EXPECT_EQ(delle_linee(m), "K-CTR-251 v1 x1");
    EXPECT_TRUE(contiene(controlla(m).testo(), "Corsa di linea CL-000001 (versione 1): la corsa C-CL-000001 non c'e' nel pacchetto.")) << controlla(m).testo();
    m = con("linee.json", [](JsonDati& d) { d["linee"][0].erase("elementi"); });   // una corsa la fa, ma il registro non dice il suo servizio
    EXPECT_TRUE(contiene(delle_linee(m), "K-CTR-251 v1")) << delle_linee(m);
    m = con("gruppi_servizi.json", [](JsonDati& d) { per_codice_json(d["gruppi_servizi"], "LOTTO-A")["servizi"] = {"S-LIN-B610"}; });
    EXPECT_EQ(delle_linee(m), "K-CTR-251 v2 x1");
    EXPECT_TRUE(contiene(controlla(m).testo(), "nel gruppo di servizi LOTTO-A (gruppi_servizi.json) manca il servizio S-LN-000001")) << controlla(m).testo();
    for (const char* campo : {"nome", "nota"}) {
        m = con("gruppi_servizi.json", [&](JsonDati& d) { per_codice_json(d["gruppi_servizi"], "LOTTO-A")[campo] = "Un altro testo"; });
        EXPECT_EQ(delle_linee(m), "K-CTR-251 v3 x1") << campo;
        EXPECT_TRUE(contiene(controlla(m).testo(), std::string("e' diverso il campo \"") + campo + "\"")) << controlla(m).testo();
    }
}

// --- K-CTR-253: le date del contratto ---------------------------------------------------------------------------------------------------------

TEST(LineeControlli, UnaVersioneFuoriDalleDateDelContratto) {
    LineRegister r = due_linee();
    r.trips[0].versions[0].valid.to = giorno("2027-09-30");   // CT-LIN vale fino al 2027-08-31
    const PacchettoInMemoria m = con_registro(pacchetto_demo(), r);
    EXPECT_EQ(delle_linee(m), "K-CTR-253 v0 x1");
    EXPECT_TRUE(contiene(controlla(m).testo(), "vale dal 2026-09-14 al 2027-09-30, ma il contratto CT-LIN (Linee e supporto alle linee) vale dal 2026-09-01 al 2027-08-31")) << controlla(m).testo();
    EXPECT_EQ(controlla(m).errori_nei_dati, 0);
    r = due_linee();   // la corsa del sabato fa due linee dello stesso contratto: un avviso solo
    r.trips[1].versions[0].valid.from = giorno("2026-08-29");
    EXPECT_EQ(delle_linee(con_registro(pacchetto_demo(), r)), "K-CTR-253 v0 x1");
}

// --- K-CTR-254: il registro cambiato a mano ------------------------------------------------------------------------------------------------------

// Ogni variante: un errore solo, che ferma la giornata, e nessun avviso in piu' sugli elementi che dipendono da quel punto.
TEST(LineeControlli, OgniErroreDelRegistroCambiatoAMano) {
    const auto prova = [](int variante, const char* messaggio, const std::function<void(JsonDati&)>& f) {
        const PacchettoInMemoria m = con("linee.json", f);
        const Controllo c = controlla(m);
        EXPECT_EQ(delle_linee(m), "K-CTR-254 v" + std::to_string(variante) + " x1") << messaggio << "\n" << c.testo();
        EXPECT_TRUE(contiene(c.testo(), messaggio)) << "atteso: " << messaggio << "\n" << c.testo();
        EXPECT_EQ(c.errori_nei_dati, 1) << c.testo();
        // Finche' non torna, nessun comando scrive.
        const std::string e = errore(m, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Un'altra"});
        EXPECT_TRUE(contiene(e, "il registro delle linee ha un errore (K-CTR-254")) << e;
    };
    const auto altra_versione = [](JsonDati& d, int numero, const char* dal, const char* al) {
        JsonDati v = versione_json(d, 0);
        v["numero"] = numero;
        v["dal"] = dal;
        v["al"] = al;
        v["elementi"] = {{"corsa", "C-CL-000001-V2"}, {"calendario", "CAL-CL-000001-V2"}};
        d["corse"][0]["versioni"].push_back(v);
    };
    prova(0, "vale negli stessi giorni della versione 1 (dal 2027-02-01 al 2027-06-10)", [&](JsonDati& d) { altra_versione(d, 2, "2027-02-01", "2027-06-18"); });
    prova(1, "comincia il 2026-09-14 e finisce il 2026-09-01, prima di cominciare", [](JsonDati& d) { versione_json(d, 0)["al"] = "2026-09-01"; });
    prova(2, "due pezzi hanno lo stesso tratto", [](JsonDati& d) { versione_json(d, 1)["linee"][0]["a"]["luogo"] = "F-CASTELROVO-ALTO"; });
    prova(2, "un tratto non e' in nessun pezzo", [](JsonDati& d) { versione_json(d, 1)["linee"][1]["da"]["luogo"] = "F-CASTELROVO-ALTO"; });
    prova(3, "la linea LN-000009 non c'e' nel registro", [](JsonDati& d) { versione_json(d, 0)["linee"][0]["linea"] = "LN-000009"; });
    prova(4, "il lotto LOTTO-CHE-NON-CE non c'e' nel registro", [](JsonDati& d) { d["linee"][0]["lotto"] = "LOTTO-CHE-NON-CE"; });
    prova(5, "ha il contratto CT-LIN (Linee e supporto alle linee), ma il suo lotto LOTTO-A (Lotto A) ha il contratto CT-SCU", [](JsonDati& d) { d["lotti"][0]["contratto"] = "CT-SCU"; });
    prova(6, "vale fino al 2027-06-10, ma la linea LN-000001 (La linea delle 6.03) finisce il 2027-06-08", [](JsonDati& d) {
        d["linee"][0]["fine"] = {{"dal", "2027-06-08"}, {"decisa_da", "committente"}, {"data", "2027-05-01"}, {"riferimento", "prova"}, {"utente", "TITOLARE"}};
    });
    prova(7, "Il codice LN-000002 non e' nella forma del registro delle linee, o e' oltre l'ultimo numero dato (1)", [](JsonDati& d) { d["ultimo_numero_linea"] = 1; });
    prova(7, "Il codice CL-000002 non e' nella forma", [](JsonDati& d) { d["ultimo_numero_corsa"] = 1; });
    prova(8, "un orario torna indietro (F-CASTELROVO-ALTO)", [](JsonDati& d) { versione_json(d, 0)["fermate"][2]["orario"] = "06:00"; });
    prova(8, "una fermata e' in un luogo privato (PP-01)", [](JsonDati& d) { versione_json(d, 0)["fermate"][2]["luogo"] = "PP-01"; });
    prova(8, "il calendario di base e' fatto dal registro delle linee, o ci arriva (CAL-CL-000002)", [](JsonDati& d) { versione_json(d, 0)["calendario_base"] = "CAL-CL-000002"; });
    prova(9, "c'e' un'altra versione con lo stesso numero", [&](JsonDati& d) {
        versione_json(d, 0)["al"] = "2027-01-31";
        altra_versione(d, 1, "2027-02-01", "2027-06-10");
    });
}
// La fine annotata a mano dopo l'ultimo giorno delle corse non e' un errore: nessuna corsa la fa da quel giorno.
TEST(LineeControlli, UnaFineCheNonTagliaNienteTorna) {
    EXPECT_EQ(delle_linee(con("linee.json", [](JsonDati& d) {
                  d["linee"][0]["fine"] = {{"dal", "2027-06-11"}, {"decisa_da", "azienda"}, {"data", "2027-05-01"}, {"riferimento", "prova"}, {"utente", "TITOLARE"}};
              })),
              "");
}

// --- Il tipo del servizio: mai conosciuto attraverso linee.json (K-017) -------------------------------------------------------------------------------

struct Chiuso {
    PacchettoInMemoria normali;
    std::vector<kzero::api::Voce> voci;
};
Lettura senza_particolari(const PacchettoInMemoria& m, Chiuso& c) {
    namespace chiusura = kzero::api::chiusura;
    static const std::string id(32, 'a');
    chiusura::Separazione s = chiusura::separa(lettura(m));
    for (auto& [file, doc] : s.normali) c.normali.file[file] = chiusura::testo_file(file == "pacchetto.json" ? chiusura::manifesto_chiuso(doc, id, 1) : doc);
    c.normali.file["cassaforte.kzc"] = "finta";
    c.voci = std::move(s.contenuto.personali);
    kzero::api::ValoriCassaforte v;
    v.leggibili = {true, false};
    v.id = id;
    v.generazione = 1;
    for (const kzero::api::Voce& x : c.voci) v.voci.push_back(&x);
    return kzero::api::leggi_pacchetto(c.normali, &v);
}
// Sabotaggio: il tipo del servizio di una linea ricavato dal registro.
TEST(LineeControlli, IlTipoDelServizioNonSiConosceDalRegistro) {
    Chiuso a, b;
    const Lettura l = senza_particolari(due(), a);
    ASSERT_TRUE(l.forma_valida());
    const Index idx(l.pacchetto);
    for (const char* c : {"S-LN-000001", "S-LN-000002"}) {
        EXPECT_FALSE(idx.service(c)->kind.known()) << c;
        EXPECT_FALSE(idx.service(c)->groups.front().type.known()) << c;
    }
    // Nel file normale resta solo il registro, senza il tipo; il tipo sta nella cassaforte.
    const JsonDati registro = documento(a.normali, "linee.json");
    for (const JsonDati& x : registro.at("linee")) EXPECT_FALSE(x.contains("tipo") || x.at("elementi").contains("tipo")) << x.dump();
    EXPECT_FALSE(contiene(a.normali.file.at("linee.json"), "utenti_linea"));
    // Chi non ha il permesso vede lo stesso resoconto e lo stesso elenco anche se il tipo e' un altro.
    const Lettura altro = senza_particolari(con("servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["tipo"] = "ncc"; }), b);
    const auto resoconto = [](const Lettura& x) {
        std::string t;
        const kzero::api::Resoconto r = kzero::api::controlla_lettura(x, {true, false});
        for (const kzero::api::ProblemaPresentato& p : r.problemi) t += p.codice + " " + p.messaggio + "\n";
        kzero::api::accesso::LetturaPerComando lc;
        lc.lettura = x;
        lc.visibilita = {true, false};
        return t + kzero::api::linee_su(*kzero::api::trova_comando("linee"), par(), std::move(lc)).uscita;
    };
    EXPECT_EQ(resoconto(l), resoconto(altro));
    EXPECT_TRUE(contiene(resoconto(l), "Linea LN-000001"));
    // I controlli degli elementi non dicono niente del tipo che l'utente non puo' leggere.
    EXPECT_FALSE(contiene(resoconto(l), "K-CTR-251")) << resoconto(l);
}

// --- I comandi delle schede non toccano gli elementi delle linee ----------------------------------------------------------------------------------------

// Gli elementi del registro come stanno nei file, e il registro.
std::map<std::string, JsonDati> elementi_nei_file(const PacchettoInMemoria& m) {
    std::map<std::string, JsonDati> v{{"linee.json", documento(m, "linee.json")}};
    for (const char* f : {"servizi", "corse", "calendari"}) {
        const JsonDati d = documento(m, std::string(f) + ".json");
        for (const JsonDati& x : d.at(f))
            if (const auto c = x.at("codice").get<std::string>(); contiene(c, "LN-0") || contiene(c, "CL-0")) v[c] = x;
    }
    JsonDati g = documento(m, "gruppi_servizi.json");
    v["LOTTO-A"] = per_codice_json(g["gruppi_servizi"], "LOTTO-A");
    return v;
}
// Sabotaggio: un comando delle schede che cancella o riscrive un elemento delle linee.
TEST(LineeControlli, IComandiDelleSchedeNonToccanoLeLinee) {
    // Il pacchetto delle schede (K-029) con le linee scritte dentro, e i campi scritti a mano su un servizio delle linee.
    PacchettoInMemoria m = con_due_linee(ditta::base());
    cambia(m, "servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["regole"] = {{"posti_minimi", 20}}; });
    const std::map<std::string, JsonDati> prima = elementi_nei_file(m);
    ASSERT_EQ(prima.size(), 1u + 2u + 2u + 4u + 1u);
    const auto uguali = [&](const PacchettoInMemoria& x, const char* passo) {
        const std::map<std::string, JsonDati> dopo = elementi_nei_file(x);
        for (const auto& [c, j] : prima) EXPECT_TRUE(dopo.count(c) && dopo.at(c) == j) << passo << ": " << c;
        EXPECT_EQ(dopo.size(), prima.size()) << passo;
        EXPECT_EQ(controlla(x).quanti("K-CTR-251") + controlla(x).quanti("K-CTR-254"), 0) << passo;
    };
    m = posti::con_tutte_le_schede(m, posti::fogli_k028(), "2026-11-12");   // una rilettura del file intero delle schede del committente
    uguali(m, "leggi-schede");
    m = ditta::con_la_copia(m, true);
    uguali(m, "nuova-scheda-ditta e lega-scheda-ditta");
    m = ditta::stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25", {"come: a voce"});
    uguali(m, "stato-scheda-ditta");
    kzero::api::Parametri p = ditta::par("tolta (prova)", "2026-11-27");
    p.scheda = "SD-000001";
    p.tutte = true;
    m = ditta::passo(m, "togli-scheda-ditta", p).m;
    uguali(m, "togli-scheda-ditta");
    // E il contrario: i comandi delle linee non toccano gli elementi delle schede.
    const auto altri = [](const PacchettoInMemoria& x) {
        std::map<std::string, JsonDati> v;
        for (const char* f : {"servizi", "corse", "calendari", "gruppi_servizi"}) {
            const JsonDati d = documento(x, std::string(f) + ".json");
            for (const JsonDati& y : d.at(f))
                if (const auto c = y.at("codice").get<std::string>(); !contiene(c, "LN-0") && !contiene(c, "CL-0") && c != "LOTTO-A") v[std::string(f) + " " + c] = y;
        }
        v["schede"] = documento(x, "schede_servizi.json");
        return v;
    };
    const PacchettoInMemoria y = passo(m, "cambia-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; q.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"}).m;
    EXPECT_EQ(altri(m), altri(y));
}

}  // namespace
