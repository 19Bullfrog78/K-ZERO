// K-Zero - prove dei comandi dei cambi temporanei delle linee (K-046, punto 2): nuova-deviazione, correggi-deviazione, chiudi-deviazione,
// togli-deviazione, interrompi-corse, correggi-interruzione, chiudi-interruzione, togli-interruzione, aggiungi-date-corsa, togli-date-corsa, e
// kzero linee. Sul pacchetto in memoria (linea_su); la cassaforte, il registro e i permessi li provano test_registro_comandi.cpp e le prove sul
// programma. Dati inventati.
//
// Il pacchetto: la linea 1 (B-C, lunedi' - venerdi', CL-000001) nel lotto LOTTO-A, la linea 2 fuori, la corsa del sabato CL-000002 che fa tutte e due.
#include <gtest/gtest.h>

#include <regex>

#include "linee_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

#define C_E(testo, x) EXPECT_TRUE(contiene(testo, x)) << "manca \"" << (x) << "\" in:\n" << (testo)
#define NON_C_E(testo, x) EXPECT_FALSE(contiene(testo, x)) << "c'e' \"" << (x) << "\" in:\n" << (testo)

using Righe = std::vector<std::string>;
const PacchettoInMemoria& due() {
    static const PacchettoInMemoria m = con_due_linee(pacchetto_demo());
    return m;
}
Cambia dev(const char* dal, const char* al = "", const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
    };
}
Cambia quale(int n, const char* al = "", bool riapri = false, const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.deviazione = n;
        if (*al) p.al = giorno(al);
        p.riapri = riapri;
    };
}
Cambia ferma(const char* corse, const char* dal, const char* al = "", const char* chi = "causa_esterna") {
    return [=](auto& p) {
        p.corse = corse;
        p.dal = giorno(dal);
        if (*al) p.al = giorno(al);
        p.decisa_da = chi;
    };
}
Cambia date(const char* quali, const char* corsa = "CL-000001") {
    return [=](auto& p) {
        p.corsa = corsa;
        p.date = quali;
    };
}
const Righe kSalta = {"motivo: Lavori a Castelrovo", "togli fermata: F-CASTELROVO-ALTO", "km: F-PRADELLO pieni 12,0"};
std::string gira(const PacchettoInMemoria& m, const char* d, const char* corsa = "CL-000001") { return linee::gira(lettura(m), corsa, giorno(d)); }
JsonDati corsa_json(const PacchettoInMemoria& m, const char* corsa = "CL-000001") {
    JsonDati d = documento(m, "linee.json");
    return per_codice_json(d["corse"], corsa);
}
Cambia json(const Cambia& f) {
    return [f](auto& p) {
        f(p);
        p.formato = kzero::api::Formato::Json;
    };
}
// Dopo ogni comando riuscito: nessun errore nuovo nei dati, e mai due corse lo stesso giorno (gira lancia).
void a_posto(const PacchettoInMemoria& m, const std::string& quale) {
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << quale << "\n" << c.testo();
    for (const char* x : {"K-CTR-013", "K-CTR-014", "K-CTR-251", "K-CTR-254"}) EXPECT_EQ(c.quanti(x), 0) << quale << "\n" << c.testo();
    const Lettura l = lettura(m);
    for (const LineTrip& t : l.pacchetto.line_register.trips) giorni_della_corsa(l, t.code);
}

}  // namespace

// Due settimane con una fermata saltata: la versione non cambia, il turno va aggiornato a mano (aggiungi, mai sostituisci).
TEST(LineeTemporaneiComandi, DeviazioneNuova) {
    const PacchettoInMemoria m = con_turno(due(), "T-LN", {"C-CL-000001"});
    const Passo p = passo(m, "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta);
    C_E(p.uscita, "Deviazione 1 della corsa CL-000001 (B-C delle 6.03), nuova: dal 2026-10-05 al 2026-10-16, dal contenuto della versione 1. Motivo: Lavori a Castelrovo.");
    C_E(p.uscita, "CL-000001 deviazione 1 (versione 1): nuova, dal 2026-10-05 al 2026-10-16; corsa C-CL-000001-D1.");
    C_E(p.uscita, "Giornate che cambiano: 10 giornate, dal 2026-10-05 al 2026-10-16.");
    C_E(p.uscita, "nel turno T-LN aggiungi la corsa C-CL-000001-D1 (06:03) dopo la corsa C-CL-000001 (06:03), senza togliere C-CL-000001: serve agli altri giorni");
    NON_C_E(p.uscita, "sostituisci");
    NON_C_E(p.uscita, "Non gira piu'");
    EXPECT_EQ(documento(p.m, "turni.json"), documento(m, "turni.json"));   // il turno non cambia da solo
    EXPECT_EQ(gira(p.m, "2026-10-02"), "C-CL-000001");
    EXPECT_EQ(gira(p.m, "2026-10-05"), "C-CL-000001-D1");
    EXPECT_EQ(gira(p.m, "2026-10-19"), "C-CL-000001");
    const JsonDati c = corsa_json(p.m), prima = corsa_json(m);
    EXPECT_EQ(c.at("versioni"), prima.at("versioni"));   // la versione e il codice della sua corsa sono quelli di prima
    EXPECT_EQ(c.at("deviazioni").at(0).at("fermate").size(), 3u);
    EXPECT_FALSE(c.at("deviazioni").at(0).contains("giorni"));
    a_posto(p.m, "nuova");
    // Il mercato: solo il giovedi', in un altro periodo; il numero va avanti.
    const Passo g = passo(p.m, "nuova-deviazione", dev("2027-02-01", "2027-03-31"), {"motivo: Mercato", "giorni: giovedi", "orario: F-STAZIONE 05:55"});
    C_E(g.uscita, "Deviazione 2 della corsa CL-000001 (B-C delle 6.03), nuova: dal 2027-02-01 al 2027-03-31, solo giovedi");
    C_E(g.uscita, "aggiungi la corsa C-CL-000001-D2 (05:55) prima della corsa C-CL-000001 (06:03)");
    EXPECT_EQ(gira(g.m, "2027-02-04"), "C-CL-000001-D2");
    EXPECT_EQ(gira(g.m, "2027-02-05"), "C-CL-000001");
    a_posto(g.m, "giovedi'");
    // JSON.
    const JsonDati j = JsonDati::parse(passo(m, "nuova-deviazione", json(dev("2026-10-05", "")), kSalta).uscita);
    EXPECT_EQ(j.at("schema_versione"), 2);
    EXPECT_EQ(j.at("azione"), "deviazione_nuova");
    EXPECT_EQ(j.at("deviazione"), 1);
    EXPECT_EQ(j.at("versione"), 1);
    EXPECT_EQ(j.at("deviazioni"), JsonDati::parse(R"([{"corsa":"CL-000001","deviazione":1,"versione":1,"stato":"nuova","prima":null,"dopo":{"dal":"2026-10-05","al":null},"elemento":"C-CL-000001-D1"}])"));
    EXPECT_EQ(j.at("giornate_tolte").at("quante"), 0);
    EXPECT_GT(j.at("giornate_cambiate").at("quante").get<int>(), 150);
}

// I rifiuti di una deviazione nuova.
TEST(LineeTemporaneiComandi, DeviazioneNuovaRifiutata) {
    const auto no = [](const Cambia& f, const Righe& r) { return errore(due(), "nuova-deviazione", f, r); };
    C_E(no(dev("2026-10-05"), {"togli fermata: F-CASTELROVO-ALTO"}), "serve anche \"motivo: ...\"");
    C_E(no(dev("2027-07-05"), kSalta), "il 2027-07-05 la corsa CL-000001 non ha nessuna versione");
    C_E(no(dev("2026-09-13"), kSalta), "non ha nessuna versione");
    C_E(no(dev("2027-05-03", "2027-06-11"), kSalta), "dopo la fine della versione 1 della corsa CL-000001 (dal 2026-09-14 al 2027-06-10): una deviazione sta tutta dentro la sua versione");
    C_E(no(dev("2026-10-05", "2026-10-04"), kSalta), "prima di cominciare");
    C_E(no(dev("2026-10-10", "2026-10-11"), kSalta), "non avrebbe nessun giorno in cui la corsa gira");   // sabato e domenica
    C_E(no(dev("2026-12-08", "2026-12-08"), kSalta), "non avrebbe nessun giorno");                         // un festivo
    C_E(no(dev("2026-10-05"), {"motivo: Lavori"}), "farebbe esattamente quello che fa la versione 1");
    C_E(no(dev("2026-10-05"), {"motivo: Lavori", "giorni: giovedi"}), "farebbe esattamente quello che fa la versione 1");
    C_E(no(dev("2026-10-05"), {"motivo: Lavori", "giorni: sabato", "orario: F-STAZIONE 06:01"}), "ha scritto il giorno sabato, che la versione 1 non ha");
    C_E(no(dev("2026-10-05"), {"motivo: Lavori", "linea: LN-000002"}), "una deviazione fa sempre le linee della sua versione (LN-000001)");
    C_E(no(dev("2026-10-05"), {"motivo: Lavori", "calendario: CAL-FESTIVI"}), "\"calendario\" non e' tra i valori che questo comando legge");
    C_E(no(dev("2026-10-05"), {"motivo: Lavori", "al: 2026-10-06"}), "\"al\" non e' tra i valori");
    C_E(no(dev("2026-10-05", "", "CL-000002"), {"motivo: Lavori", "togli fermata: F-STAZIONE"}), "la fermata F-STAZIONE era il confine tra i pezzi di due linee");
    C_E(no([](auto& p) { p.corsa = "CL-000009"; p.dal = giorno("2026-10-05"); }, kSalta), "K-ERR-077");
    // Il testo esposto da solo e' un valore diverso (D7); i pezzi nuovi anche.
    EXPECT_EQ(no(dev("2026-10-05"), {"motivo: Lavori", "testo esposto: DEVIATA PER LAVORI"}), "");
    const Righe pezzi = {"motivo: Lavori", "togli fermata: F-STAZIONE", "linea: LN-000002 / da F-LAGOBELLO / a F-CASTELROVO-ALTO", "linea: LN-000001 / da F-CASTELROVO-ALTO / a F-PRADELLO"};
    const Passo p = passo(due(), "nuova-deviazione", dev("2026-10-05", "", "CL-000002"), pezzi);
    a_posto(p.m, "pezzi nuovi");
    EXPECT_EQ(corsa_json(p.m, "CL-000002").at("deviazioni").at(0).at("linee").at(0).at("a").at("luogo"), "F-CASTELROVO-ALTO");
}

// Due deviazioni non prendono mai lo stesso giorno, anche di domenica (D4); il rifiuto dice come fare per il mercato durante i lavori.
TEST(LineeTemporaneiComandi, DueDeviazioni) {
    const PacchettoInMemoria m = passo(due(), "nuova-deviazione", dev("2026-10-05", "2026-10-18"), kSalta).m;
    const Righe mercato = {"motivo: Mercato", "giorni: giovedi", "orario: F-STAZIONE 05:55"};
    std::string e = errore(m, "nuova-deviazione", dev("2026-10-01", "2026-12-17"), mercato);
    C_E(e, "il 2026-10-08 lo prenderebbero due deviazioni della stessa corsa: la deviazione 2 (dal 2026-10-01 al 2026-12-17) e la deviazione 1 (dal 2026-10-05 al 2026-10-18)");
    C_E(e, "scrivere i giorni anche nella deviazione 1 (gli altri: \"giorni: ...\"), e in quella di alcuni giorni tutte e due le modifiche");
    e = errore(m, "nuova-deviazione", dev("2026-10-18", "2026-11-06"), {"motivo: Altri lavori", "orario: F-STAZIONE 05:55"});   // il 18 e' domenica
    C_E(e, "il 2026-10-18 lo prenderebbero due deviazioni");
    C_E(e, "anche quelli in cui la corsa non gira");
    a_posto(passo(m, "nuova-deviazione", dev("2026-10-19", "2026-11-06"), {"motivo: Altri lavori", "orario: F-STAZIONE 05:55"}).m, "attaccate");
    // Come dice il rifiuto.
    PacchettoInMemoria x = passo(m, "correggi-deviazione", quale(1), {"giorni: lunedi, martedi, mercoledi, venerdi"}).m;
    x = passo(x, "nuova-deviazione", dev("2026-10-01", "2026-12-17"), {"motivo: Mercato e lavori", "giorni: giovedi", "orario: F-STAZIONE 05:55", "togli fermata: F-CASTELROVO-ALTO"}).m;
    EXPECT_EQ(gira(x, "2026-10-07"), "C-CL-000001-D1");
    EXPECT_EQ(gira(x, "2026-10-08"), "C-CL-000001-D2");
    a_posto(x, "il mercato durante i lavori");
    // Un taglio della versione non nasconde che dopo, annullata la fine, sarebbero due: il giovedi' dopo la fine.
    PacchettoInMemoria f = passo(due(), "nuova-deviazione", dev("2027-04-01", "2027-06-04"), mercato).m;
    f = passo(f, "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000002"; }).m;
    f = passo(f, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-05-10"); p.decisa_da = "committente"; }).m;   // un lunedi'
    C_E(errore(f, "nuova-deviazione", dev("2027-05-07"), kSalta), "il 2027-05-13 lo prenderebbero due deviazioni");
}

// Aperta, chiusa, riaperta, corretta.
TEST(LineeTemporaneiComandi, CorreggiEChiudi) {
    const PacchettoInMemoria base = con_turno(due(), "T-LN", {"C-CL-000001"});
    const Passo a = passo(base, "nuova-deviazione", dev("2027-05-03"), kSalta);
    C_E(a.uscita, "La deviazione e' APERTA: adesso vale fino al 2027-06-10, la fine della sua versione. Quando finisce, chiuderla (kzero chiudi-deviazione --corsa CL-000001 --deviazione 1 --al ...)");
    C_E(errore(a.m, "chiudi-deviazione", quale(1)), "Serve --al (l'ultimo giorno) oppure --riapri.");
    C_E(errore(a.m, "chiudi-deviazione", quale(1, "2027-06-11")), "dopo la fine della versione 1");
    C_E(errore(a.m, "chiudi-deviazione", quale(1, "2027-05-02")), "prima di cominciare");
    C_E(errore(a.m, "chiudi-deviazione", quale(1, "", true)), "e' gia' aperta");
    C_E(errore(a.m, "chiudi-deviazione", quale(7, "2027-05-14")), "K-ERR-077");
    const Passo c = passo(a.m, "chiudi-deviazione", quale(1, "2027-05-14"));
    C_E(c.uscita, "chiusa, l'ultimo giorno e' il 2027-05-14. Dal giorno dopo la corsa torna al percorso della versione 1.");
    C_E(c.uscita, "Giornate che cambiano: ");
    EXPECT_EQ(gira(c.m, "2027-05-14"), "C-CL-000001-D1");
    EXPECT_EQ(gira(c.m, "2027-05-17"), "C-CL-000001");
    EXPECT_EQ(corsa_json(c.m).at("deviazioni").at(0).at("correzioni").at(0).at("cosa"), JsonDati({"al"}));
    C_E(errore(c.m, "chiudi-deviazione", quale(1, "2027-05-21")), "ha gia' la fine (2027-05-14): per cambiarla kzero correggi-deviazione");
    a_posto(c.m, "chiusa");
    const Passo r = passo(c.m, "chiudi-deviazione", quale(1, "", true));
    C_E(r.uscita, "riaperta (finiva il 2027-05-14)");
    EXPECT_EQ(gira(r.m, "2027-05-17"), "C-CL-000001-D1");
    // Correggere: il periodo, i giorni, il motivo e il contenuto; lo stesso codice della corsa.
    const PacchettoInMemoria con_d1 = con_turno(c.m, "T-DEV", {"C-CL-000001-D1"});
    const Passo q = passo(con_d1, "correggi-deviazione", quale(1), {"dal: 2027-05-04", "al: aperta", "giorni: martedi, giovedi", "motivo: Lavori in piazza", "orario: F-STAZIONE 06:00"});
    C_E(q.uscita, "Cosa cambia: dal, al, motivo, giorni, orari.");
    C_E(q.uscita, "(prima dal 2027-05-03 al 2027-05-14)");
    C_E(q.uscita, "nel turno T-DEV c'e' la corsa C-CL-000001-D1: da adesso vale il suo contenuto nuovo");
    C_E(q.uscita, "nel turno T-LN aggiungi la corsa C-CL-000001-D1 (06:00) prima della corsa C-CL-000001 (06:03)");
    EXPECT_EQ(gira(q.m, "2027-05-05"), "C-CL-000001");
    EXPECT_EQ(gira(q.m, "2027-05-06"), "C-CL-000001-D1");
    a_posto(q.m, "corretta");
    const Passo g = passo(q.m, "correggi-deviazione", quale(1), {"giorni: della versione"});
    C_E(g.uscita, "Cosa cambia: giorni.");
    NON_C_E(g.uscita, "contenuto nuovo");
    EXPECT_FALSE(corsa_json(g.m).at("deviazioni").at(0).contains("giorni"));
    for (const auto& [righe, testo] : std::vector<std::pair<Righe, std::string>>{
             {{"motivo: Lavori a Castelrovo"}, "nessun valore cambia"},
             {{"dal: 2026-09-13"}, "fuori dal periodo della versione 1"},
             {{"al: 2027-06-30"}, "dopo la fine della versione 1"},
             {{"fermata: 06:03 / F-STAZIONE", "fermata: 06:08 / F-VALFONDA-PIAZZA / transito", "fermata: 06:20 / F-CASTELROVO-ALTO / km 8,4", "fermata: 06:27 / F-PRADELLO / km 5,1"},
              "farebbe esattamente quello che fa la versione 1"},
             {{"giorni: domenica"}, "ha scritto il giorno domenica"}})
        C_E(errore(c.m, "correggi-deviazione", quale(1), righe), testo);
}

// Togliere: rifiutato se un turno, un blocco o modo_corse usa la sua corsa; il numero non si da' piu'.
TEST(LineeTemporaneiComandi, TogliDeviazione) {
    const PacchettoInMemoria m = passo(due(), "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta).m;
    C_E(errore(con_turno(m, "T-LN", {"C-CL-000001", "C-CL-000001-D1"}), "togli-deviazione", quale(1)), "la corsa C-CL-000001-D1 e' usata dal turno T-LN");
    const Passo p = passo(m, "togli-deviazione", quale(1));
    C_E(p.uscita, "Quei giorni la corsa fa il percorso della versione 1; il numero 1 non si da' piu'.");
    EXPECT_EQ(gira(p.m, "2026-10-05"), "C-CL-000001");
    NON_C_E(p.m.file.at("corse.json"), "-D1");
    NON_C_E(p.m.file.at("calendari.json"), "-D1");
    EXPECT_EQ(documento(p.m, "linee.json").at("tolte").at(0).at("deviazioni"), JsonDati({1}));
    a_posto(p.m, "tolta");
    const Passo d = passo(p.m, "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta);
    C_E(d.uscita, "Deviazione 2 della corsa CL-000001");
}

// Uno sciopero su un lotto e su piu' linee: tutte o nessuna; una corsa che fa anche un'altra linea; quelle che non girano.
TEST(LineeTemporaneiComandi, InterruzioneDiUnGruppo) {
    const auto lotto = [](const char* dal, const char* al) { return [=](auto& p) { p.lotto = "LOTTO-A"; p.dal = giorno(dal); p.al = giorno(al); p.decisa_da = "azienda"; }; };
    const auto linee_ = [](const char* l, const char* dal, const char* al) { return [=](auto& p) { p.linee = l; p.dal = giorno(dal); p.al = giorno(al); p.decisa_da = "causa_esterna"; }; };
    // Un lunedi': la corsa del sabato (che fa anche la linea 2) quel giorno non gira.
    const PacchettoInMemoria m = con_turno(due(), "T-LN", {"C-CL-000001"});
    const Passo p = passo(m, "interrompi-corse", lotto("2026-11-16", "2026-11-16"), {"motivo: Sciopero"});
    C_E(p.uscita, "Interruzione dal 2026-11-16 al 2026-11-16, decisa dall'azienda: si ferma la corsa CL-000001. Motivo: Sciopero.");
    C_E(p.uscita, "In quei giorni non girano, quindi non cambiano: CL-000002.");
    C_E(p.uscita, "nel turno T-LN la corsa C-CL-000001 non c'e' il 2026-11-16: il turno non si cambia");
    EXPECT_EQ(documento(p.m, "turni.json"), documento(m, "turni.json"));
    EXPECT_EQ(gira(p.m, "2026-11-16"), "");
    EXPECT_FALSE(corsa_json(p.m, "CL-000002").contains("interruzioni"));
    EXPECT_EQ(corsa_json(p.m).at("interruzioni").at(0).at("decisa_da"), "azienda");
    a_posto(p.m, "sciopero");
    // Un sabato compreso: quella corsa fa anche la linea 2, che non e' nel lotto. Niente si scrive.
    std::string e = errore(due(), "interrompi-corse", lotto("2026-11-13", "2026-11-14"), {"motivo: Sciopero"});
    C_E(e, "la corsa CL-000002 fa anche LN-000002");
    C_E(e, "--corse \"CL-...;CL-...\"");
    const Passo t = passo(due(), "interrompi-corse", linee_("LN-000001;LN-000002", "2026-11-13", "2026-11-14"), {"motivo: Sciopero"});
    C_E(t.uscita, "si fermano 2 corse, CL-000001, CL-000002");
    EXPECT_EQ(gira(t.m, "2026-11-13"), "");
    EXPECT_EQ(gira(t.m, "2026-11-14", "CL-000002"), "");
    a_posto(t.m, "tutte e due");
    // Nessuna gira: rifiuto. Una sola corsa che non gira: rifiuto.
    C_E(errore(due(), "interrompi-corse", lotto("2026-11-15", "2026-11-15"), {"motivo: Sciopero"}), "nessuna delle corse gira");
    C_E(errore(due(), "interrompi-corse", ferma("CL-000002", "2026-11-16", "2026-11-20"), {"motivo: Neve"}), "la corsa CL-000002 non gira mai");
    C_E(errore(due(), "interrompi-corse", ferma("CL-000001", "2026-11-16", "", "sindaco"), {"motivo: Neve"}), "--decisa-da e' uno di questi: azienda, causa_esterna, committente.");
    C_E(errore(due(), "interrompi-corse", [](auto& q) { q.dal = giorno("2026-11-16"); q.decisa_da = "azienda"; }, {"motivo: Neve"}), "Serve uno solo tra --corse");
    C_E(errore(due(), "interrompi-corse", ferma("CL-000001", "2026-11-16"), {}), "serve anche \"motivo: ...\"");
    // JSON.
    const JsonDati j = JsonDati::parse(passo(due(), "interrompi-corse", json(lotto("2026-11-16", "2026-11-16")), {"motivo: Sciopero"}).uscita);
    EXPECT_EQ(j.at("interruzioni"), JsonDati::parse(R"([{"corsa":"CL-000001","stato":"nuova","prima":null,"dopo":{"dal":"2026-11-16","al":"2026-11-16"},"decisa_da":"azienda","motivo":"Sciopero"}])"));
    EXPECT_EQ(j.at("corse_saltate"), JsonDati::parse(R"([{"corsa":"CL-000002","perche":"non_gira","interruzione":null}])"));
    EXPECT_EQ(j.at("giornate_tolte").at("quante"), 1);
}

// S5: una corsa gia' ferma in tutti quei giorni si salta e si dice cosa fare; ferma solo in alcuni, rifiuto per tutte.
TEST(LineeTemporaneiComandi, UnGruppoConUnaCorsaGiaFerma) {
    const Righe sciopero = {"motivo: Sciopero"};
    const PacchettoInMemoria m = passo(due(), "interrompi-corse", ferma("CL-000001", "2026-11-09", "2026-11-13", "committente"), {"motivo: Strada chiusa"}).m;
    const Passo p = passo(m, "interrompi-corse", ferma("CL-000001;CL-000002", "2026-11-11", "2026-11-15", "azienda"), sciopero);   // da mercoledi' a domenica
    C_E(p.uscita, "La corsa CL-000001 in quei giorni e' gia' ferma per l'interruzione dal 2026-11-09 al 2026-11-13 (decisa dal committente, Strada chiusa): non ne ha un'altra. Se quella "
                  "finisce prima o si toglie, questa va scritta anche per lei (kzero interrompi-corse --corse CL-000001).");
    EXPECT_EQ(corsa_json(p.m).at("interruzioni").size(), 1u);
    EXPECT_EQ(corsa_json(p.m, "CL-000002").at("interruzioni").size(), 1u);
    a_posto(p.m, "saltata");
    const std::string e = errore(m, "interrompi-corse", ferma("CL-000001;CL-000002", "2026-11-13", "2026-11-17", "azienda"), sciopero);
    C_E(e, "la corsa CL-000001 ha gia' l'interruzione dal 2026-11-09 al 2026-11-13 (decisa dal committente, Strada chiusa), che si sovrappone");
    C_E(errore(m, "interrompi-corse", ferma("CL-000001", "2026-11-10", "2026-11-11"), sciopero), "non c'e' niente da fermare");
}

// Aperta per la neve, poi chiusa, riaperta, corretta, tolta; vale anche per la deviazione e per una versione scritta dopo.
TEST(LineeTemporaneiComandi, UnaInterruzioneAperta) {
    PacchettoInMemoria m = passo(due(), "nuova-deviazione", dev("2027-01-11", "2027-02-26"), kSalta).m;
    const Passo a = passo(con_turno(m, "T-LN", {"C-CL-000001", "C-CL-000001-D1"}), "interrompi-corse", ferma("CL-000001", "2027-02-01"), {"motivo: Neve sul passo"});
    C_E(a.uscita, "Interruzione dal 2027-02-01, aperta, decisa da una causa esterna: si ferma la corsa CL-000001.");
    C_E(a.uscita, "L'interruzione e' APERTA: resta finche' non la si chiude (kzero chiudi-interruzione --corse \"CL-000001\" --dal 2027-02-01 --al ...).");
    C_E(a.uscita, "nel turno T-LN la corsa C-CL-000001-D1 non c'e' dal 2027-02-01 al 2027-02-26, 20 giornate");
    EXPECT_EQ(gira(a.m, "2027-02-01"), "");
    EXPECT_EQ(gira(a.m, "2027-06-10"), "");
    const auto gruppo = [](const char* dal, const char* al = "", bool riapri = false) {
        return [=](auto& p) {
            p.corse = "CL-000001";
            p.dal = giorno(dal);
            if (*al) p.al = giorno(al);
            p.riapri = riapri;
        };
    };
    const Passo c = passo(a.m, "chiudi-interruzione", gruppo("2027-02-01", "2027-02-05"));
    C_E(c.uscita, "Interruzione chiusa, l'ultimo giorno e' il 2027-02-05: CL-000001.");
    C_E(c.uscita, "nel turno T-LN la corsa C-CL-000001-D1 c'e' di nuovo dal 2027-02-08 al 2027-02-26, 15 giornate");
    EXPECT_EQ(gira(c.m, "2027-02-05"), "");
    EXPECT_EQ(gira(c.m, "2027-02-08"), "C-CL-000001-D1");
    a_posto(c.m, "chiusa");
    C_E(errore(c.m, "chiudi-interruzione", gruppo("2027-02-01", "2027-02-10")), "ha gia' la fine");
    C_E(errore(c.m, "chiudi-interruzione", gruppo("2027-02-02", "2027-02-10")), "Nessuna interruzione che comincia il 2027-02-02 per CL-000001");
    C_E(errore(a.m, "chiudi-interruzione", gruppo("2027-02-01", "2027-01-31")), "prima di cominciare");
    EXPECT_EQ(gira(passo(c.m, "chiudi-interruzione", gruppo("2027-02-01", "", true)).m, "2027-02-08"), "");
    const Passo q = passo(c.m, "correggi-interruzione", gruppo("2027-02-01"), {"dal: 2027-02-02", "al: 2027-02-04", "decisa da: committente", "motivo: Neve"});
    C_E(q.uscita, "Cosa cambia: dal, al, decisa da, motivo.");
    EXPECT_EQ(gira(q.m, "2027-02-01"), "C-CL-000001-D1");
    EXPECT_EQ(gira(q.m, "2027-02-04"), "");
    const JsonDati i = corsa_json(q.m).at("interruzioni").at(0);
    EXPECT_EQ(i.at("decisa_da"), "committente");
    EXPECT_EQ(i.at("correzioni").size(), 2u);
    C_E(errore(c.m, "correggi-interruzione", gruppo("2027-02-01"), {"motivo: Neve sul passo"}), "nessun valore cambia");
    C_E(errore(c.m, "correggi-interruzione", gruppo("2027-02-01"), {"dal: 2027-02-06", "al: 2027-02-07"}), "non gira mai");
    // Una versione nuova dal 4/2: il 4 e' ancora ferma.
    const Righe righe = {"orario: F-STAZIONE 06:01"};
    PacchettoInMemoria senza = passo(q.m, "correggi-deviazione", quale(1), {"al: 2027-02-03"}).m;
    senza = passo(senza, "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-04"); }, righe).m;
    EXPECT_EQ(gira(senza, "2027-02-04"), "");
    EXPECT_EQ(gira(senza, "2027-02-05"), "C-CL-000001-V2");
    a_posto(senza, "la versione dopo");
    const Passo t = passo(q.m, "togli-interruzione", gruppo("2027-02-02"));
    C_E(t.uscita, "Interruzione dal 2027-02-02 tolta: CL-000001. Quei giorni la corsa gira di nuovo.");
    EXPECT_EQ(gira(t.m, "2027-02-04"), "C-CL-000001-D1");
    EXPECT_EQ(documento(t.m, "linee.json").at("tolte").at(0).at("interruzioni"), JsonDati({"2027-02-02"}));
    a_posto(t.m, "tolta");
}

// P5: correggere, chiudere o togliere su un gruppo di interruzioni che cominciano lo stesso giorno ma non sono uguali: rifiuto con l'elenco.
TEST(LineeTemporaneiComandi, UnGruppoDiInterruzioniDiverse) {
    PacchettoInMemoria m = passo(due(), "interrompi-corse", ferma("CL-000001", "2026-11-09", "2026-11-13"), {"motivo: Neve"}).m;
    m = passo(m, "interrompi-corse", ferma("CL-000002", "2026-11-09", "2026-11-14", "azienda"), {"motivo: Neve"}).m;
    const auto tutte = [](auto& p) { p.corse = "CL-000001;CL-000002"; p.dal = giorno("2026-11-09"); };
    for (const auto& [comando, righe] : std::vector<std::pair<std::string, Righe>>{{"correggi-interruzione", {"motivo: Frana"}}, {"togli-interruzione", {}}}) {
        const std::string e = errore(m, comando, tutte, righe);
        C_E(e, "non sono tutte uguali: CL-000001, l'interruzione dal 2026-11-09 al 2026-11-13 (decisa da una causa esterna, Neve); CL-000002, l'interruzione dal 2026-11-09 al 2026-11-14 (decisa "
               "dall'azienda, Neve)");
        C_E(e, "Indicare le corse");
    }
    C_E(errore(m, "chiudi-interruzione", [&](auto& p) { tutte(p); p.riapri = true; }), "non sono tutte uguali");
    // Uguali: insieme.
    PacchettoInMemoria u = passo(due(), "interrompi-corse", ferma("CL-000001;CL-000002", "2026-11-09", "2026-11-14"), {"motivo: Neve"}).m;
    u = passo(u, "correggi-interruzione", tutte, {"motivo: Frana"}).m;
    for (const char* c : {"CL-000001", "CL-000002"}) EXPECT_EQ(corsa_json(u, c).at("interruzioni").at(0).at("motivo"), "Frana");
    // Con il lotto: la corsa del sabato fa anche la linea 2.
    C_E(errore(u, "togli-interruzione", [](auto& p) { p.lotto = "LOTTO-A"; p.dal = giorno("2026-11-09"); }), "la corsa CL-000002 fa anche LN-000002");
    EXPECT_FALSE(corsa_json(passo(u, "togli-interruzione", tutte).m).contains("interruzioni"));
}

// Correzioni del K-046, M1: diverse per una cosa sola. Ognuna basta per il rifiuto, in tutti e tre i comandi: "togli" le toglierebbe tutte e due, "correggi" e
// "chiudi" scriverebbero in tutte e due i valori della prima.
struct UnaInterruzione {
    const char* al;    // "" = aperta
    const char* chi;
    const char* motivo;
};
void gruppo_rifiutato(const UnaInterruzione& a, const UnaInterruzione& b, const char* chiudi_al) {
    PacchettoInMemoria m = passo(due(), "interrompi-corse", ferma("CL-000001", "2026-11-09", a.al, a.chi), {std::string("motivo: ") + a.motivo}).m;
    m = passo(m, "interrompi-corse", ferma("CL-000002", "2026-11-09", b.al, b.chi), {std::string("motivo: ") + b.motivo}).m;
    const auto tutte = [](auto& p) { p.corse = "CL-000001;CL-000002"; p.dal = giorno("2026-11-09"); };
    const auto chiudi = [&](auto& p) {
        tutte(p);
        if (*chiudi_al) p.al = giorno(chiudi_al);
        else p.riapri = true;
    };
    for (const auto& [comando, f, righe] : std::vector<std::tuple<std::string, Cambia, Righe>>{
             {"correggi-interruzione", tutte, {"motivo: Strada chiusa"}}, {"chiudi-interruzione", chiudi, {}}, {"togli-interruzione", tutte, {}}}) {
        const std::string e = errore(m, comando, f, righe);
        C_E(e, "K-ERR-076") << comando;
        C_E(e, "le interruzioni che cominciano il 2026-11-09 non sono tutte uguali: CL-000001, l'interruzione dal 2026-11-09") << comando;
        C_E(e, "Indicare le corse, quelle uguali insieme (--corse)") << comando;
        // Una alla volta si puo'.
        for (const char* una : {"CL-000001", "CL-000002"})
            EXPECT_EQ(errore(m, comando, [&, &f = f](auto& p) { f(p); p.corse = una; }, righe), "") << comando << " " << una;
    }
}
TEST(LineeTemporaneiComandi, UnGruppoDiverseSoloPerLaFine) {
    gruppo_rifiutato({"2026-11-14", "azienda", "Neve"}, {"2026-11-21", "azienda", "Neve"}, "");
}
TEST(LineeTemporaneiComandi, UnGruppoDiverseSoloPerChiLHaDecisa) {
    gruppo_rifiutato({"2026-11-14", "azienda", "Neve"}, {"2026-11-14", "committente", "Neve"}, "");
    gruppo_rifiutato({"", "azienda", "Neve"}, {"", "causa_esterna", "Neve"}, "2026-11-21");   // aperte: "chiudi" con --al
}
TEST(LineeTemporaneiComandi, UnGruppoDiverseSoloPerIlMotivo) {
    gruppo_rifiutato({"2026-11-14", "azienda", "Neve"}, {"2026-11-14", "azienda", "Frana"}, "");
    gruppo_rifiutato({"", "azienda", "Neve"}, {"", "azienda", "Frana"}, "2026-11-21");
}

// Le date aggiunte: con quale contenuto girano, e i rifiuti.
TEST(LineeTemporaneiComandi, DateAggiunte) {
    PacchettoInMemoria m = passo(due(), "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta).m;
    m = passo(m, "nuova-deviazione", dev("2027-02-01", "2027-03-31"), {"motivo: Mercato", "giorni: giovedi", "orario: F-STAZIONE 05:55"}).m;
    m = passo(m, "interrompi-corse", ferma("CL-000001", "2026-11-09", "2026-11-15"), {"motivo: Neve"}).m;
    m = con_turno(m, "T-LN", {"C-CL-000001"});
    const Righe fiera = {"motivo: Fiera"};
    const Passo p = passo(m, "aggiungi-date-corsa", date("2026-10-11;2026-09-27;2027-02-07"), fiera);
    C_E(p.uscita, "il 2026-09-27 la corsa fa il percorso della versione 1, corsa C-CL-000001;");
    C_E(p.uscita, "il 2026-10-11 la corsa fa la deviazione 1 (dal 2026-10-05 al 2026-10-16), corsa C-CL-000001-D1");
    C_E(p.uscita, "il 2027-02-07 la corsa fa il percorso normale, non la deviazione 2 (che vale solo: giovedi), corsa C-CL-000001");
    C_E(p.uscita, "il 2026-09-27 il turno T-LN, che ha la corsa C-CL-000001, non c'e' (calendario CAL-FERIALI)");
    C_E(p.uscita, "Nessun turno ha la corsa C-CL-000001-D1: il 2026-10-11 non la fa nessuno");
    C_E(p.uscita, "Giornate che cambiano: 3 giornate, il 2026-09-27, il 2026-10-11, il 2027-02-07.");
    EXPECT_EQ(gira(p.m, "2026-10-11"), "C-CL-000001-D1");
    EXPECT_EQ(gira(p.m, "2027-02-07"), "C-CL-000001");
    a_posto(p.m, "date");
    for (const auto& [quando, testo] : std::vector<std::pair<const char*, std::string>>{{"2027-07-04", "non ha nessuna versione"},
                                                                                       {"2026-10-05", "gira gia'"},
                                                                                       {"2026-11-15", "c'e' l'interruzione dal 2026-11-09 al 2026-11-15 (decisa da una causa esterna, Neve): prima si toglie una delle due"},
                                                                                       {"2026-10-11", "e' gia' una data aggiunta"}})
        C_E(errore(p.m, "aggiungi-date-corsa", date(quando), fiera), testo);
    C_E(errore(m, "aggiungi-date-corsa", date("2026-10-32"), fiera), "K-ERR-014");
    C_E(errore(m, "aggiungi-date-corsa", date("2026-10-11"), {}), "serve anche \"motivo: ...\"");
    // Un'interruzione sopra una data aggiunta: rifiutata, anche se le altre corse del gruppo potrebbero.
    C_E(errore(p.m, "interrompi-corse", ferma("CL-000001;CL-000002", "2026-10-09", "2026-10-12"), {"motivo: Neve"}),
        "la corsa CL-000001 ha in quei giorni una data aggiunta (2026-10-11): prima si toglie una delle due (kzero togli-date-corsa --corsa CL-000001 --date \"2026-10-11\")");
    const Passo t = passo(p.m, "togli-date-corsa", date("2026-10-11;2026-09-27"));
    C_E(t.uscita, "tolte le date aggiunte 2026-09-27, 2026-10-11.");
    EXPECT_EQ(gira(t.m, "2026-10-11"), "");
    EXPECT_EQ(documento(t.m, "linee.json").at("tolte").at(0).at("date_aggiunte"), JsonDati({"2026-09-27", "2026-10-11"}));
    C_E(errore(t.m, "togli-date-corsa", date("2026-10-11")), "K-ERR-077");
    a_posto(t.m, "date tolte");
    // S6 e S7: una deviazione che gira solo in una data aggiunta. Togliere quella data si rifiuta.
    PacchettoInMemoria s = passo(due(), "aggiungi-date-corsa", date("2026-10-11"), fiera).m;
    s = passo(s, "nuova-deviazione", dev("2026-10-10", "2026-10-11"), kSalta).m;
    EXPECT_EQ(gira(s, "2026-10-11"), "C-CL-000001-D1");
    C_E(errore(s, "togli-date-corsa", date("2026-10-11")), "senza quelle date la deviazione 1 (dal 2026-10-10 al 2026-10-11) della corsa CL-000001 non avrebbe piu' nessun giorno");
}

// D3 con i comandi, per intero: il rifiuto, l'interruzione come dice, "cambia" che riesce, quei giorni la corsa non gira, niente K-CTR-013 ne' K-CTR-251.
TEST(LineeTemporaneiComandi, LaSospensioneAManoEntraNelRegistro) {
    PacchettoInMemoria m = due();
    cambia(m, "calendari.json", [](JsonDati& d) {
        per_codice_json(d["calendari"], "CAL-CL-000001")["sospensioni"] = JsonDati::array({{{"dal", "2027-03-10"}, {"al", "2027-03-12"}, {"motivo", "Neve sul passo"}}});
    });
    const auto cambia_ = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-03-11"); };
    const Righe righe = {"orario: F-STAZIONE 06:01"};
    C_E(errore(m, "cambia-corsa-linea", cambia_, righe), "kzero interrompi-corse --corse CL-000001 --dal 2027-03-10 --al 2027-03-12");
    const Passo i = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-10", "2027-03-12"), {"motivo: Neve"});   // "gira" si decide con la regola, non con il file
    C_E(i.uscita, "sospensione dal 2027-03-10 al 2027-03-12 (motivo: Neve sul passo). Adesso vale quello del registro delle linee");
    C_E(i.uscita, "(anche il motivo) non c'e' piu'");
    const Passo p = passo(i.m, "cambia-corsa-linea", cambia_, righe);
    for (const char* g : {"2027-03-10", "2027-03-11", "2027-03-12"}) EXPECT_EQ(gira(p.m, g), "") << g;
    EXPECT_EQ(gira(p.m, "2027-03-15"), "C-CL-000001-V2");
    a_posto(p.m, "D3");
    EXPECT_EQ(controlla(p.m).quanti("K-CTR-013"), 0);
}

// Lo stesso con una data aggiunta a mano: nel file quella domenica la corsa gira gia', ma "gira gia'" si decide con la regola del registro, non con il file;
// se no dal rifiuto non si uscirebbe con i comandi. Sabotaggio: "gira gia'" deciso con i file.
TEST(LineeTemporaneiComandi, LaDataAManoEntraNelRegistro) {
    PacchettoInMemoria m = due();
    cambia(m, "calendari.json", [](JsonDati& d) { per_codice_json(d["calendari"], "CAL-CL-000001")["date_aggiunte"] = {"2027-03-14"}; });
    EXPECT_EQ(gira(m, "2027-03-14"), "C-CL-000001");
    const auto cambia_ = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-03-11"); };
    const Righe righe = {"orario: F-STAZIONE 06:01"};
    C_E(errore(m, "cambia-corsa-linea", cambia_, righe), "la corsa CL-000001 gira anche il 2027-03-14: scriverlo come data aggiunta (kzero aggiungi-date-corsa --corsa CL-000001)");
    const Passo a = passo(m, "aggiungi-date-corsa", date("2027-03-14"), {"motivo: Fiera"});
    EXPECT_EQ(gira(a.m, "2027-03-14"), "C-CL-000001");
    a_posto(a.m, "la data nel registro");
    const Passo p = passo(a.m, "cambia-corsa-linea", cambia_, righe);
    EXPECT_EQ(gira(p.m, "2027-03-14"), "C-CL-000001-V2");
    a_posto(p.m, "la data passa alla versione nuova");
}

// Correzioni del K-046, M2: nel file, in un giorno, la corsa fa un altro percorso (la versione al posto della deviazione, o al contrario). Il comando che lo
// perderebbe si ferma, e il messaggio dice i comandi con le date. La prova li legge dal messaggio e li esegue: chi li segue arriva fino in fondo.
const Righe kPiuPresto = {"motivo: Lavori sulla strada", "orario: F-STAZIONE 05:55"}, kAncoraPrima = {"motivo: Mercato", "orario: F-STAZIONE 05:50"};
// Quello che fa la corsa ogni giorno (niente: ""), detto con il contenuto: una deviazione divisa in due ha due codici ma lo stesso contenuto.
std::map<Day, std::string> percorsi(const PacchettoInMemoria& m, const char* corsa = "CL-000001") {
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
Consiglio consiglio(const std::string& e) {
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
PacchettoInMemoria esegui(const PacchettoInMemoria& m, const std::string& comando, const Righe& stesse, const Righe& altri = {}) {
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
    ADD_FAILURE() << "comando non riconosciuto: " << comando;
    return m;
}
PacchettoInMemoria a_mano(const PacchettoInMemoria& m, const char* calendario, const std::function<void(JsonDati&)>& f) {
    PacchettoInMemoria x = m;
    cambia(x, "calendari.json", [&](JsonDati& d) { f(per_codice_json(d["calendari"], calendario)); });
    return x;
}
std::function<void(JsonDati&)> campo(const char* nome, const JsonDati& valore) {
    return [=](JsonDati& c) { c[nome] = valore; };
}
// Il rifiuto, i comandi attesi nel messaggio, il comando ripetuto: tutto riesce, e ogni giorno la corsa fa quello che diceva il file. Il comando e' uno qualunque
// che riscrive i calendari della corsa: ferma la corsa per la neve in un giorno che non c'entra (di base il venerdi' 5 marzo).
void segui_il_consiglio(const PacchettoInMemoria& m, const std::vector<std::string>& attesi, const std::string& quale, const char* dal = "2027-03-05", const char* al = "2027-03-05") {
    SCOPED_TRACE(quale);
    const Cambia neve = ferma("CL-000001", dal, al);
    std::map<Day, std::string> nel_file = percorsi(m);
    for (Day d = giorno(dal); d <= giorno(al); ++d) nel_file.erase(d);
    const std::string e = errore(m, "interrompi-corse", neve, {"motivo: Neve"});
    C_E(e, "K-ERR-076");
    const Consiglio c = consiglio(e);
    EXPECT_EQ(c.comandi, attesi) << e;
    EXPECT_TRUE(c.ripetere);
    PacchettoInMemoria x = m;
    for (const std::string& comando : c.comandi) x = esegui(x, comando, kPiuPresto);
    const Passo p = passo(x, "interrompi-corse", neve, {"motivo: Neve"});
    EXPECT_EQ(percorsi(p.m), nel_file);
    a_posto(p.m, quale);
}
const std::string kCorreggi1 = "kzero correggi-deviazione --corsa CL-000001 --deviazione 1 con ", kNuova = "kzero nuova-deviazione --corsa CL-000001 --dal ",
                  kStesse = " con lo stesso motivo e le stesse modifiche della deviazione 1", kPresi = kStesse + " (intanto in quei giorni la corsa risulta due volte: alla fine una sola)";
PacchettoInMemoria con_deviazione(const char* dal, const char* al, const Righe& altre = {}) {
    Righe r = kPiuPresto;
    r.insert(r.end(), altre.begin(), altre.end());
    return passo(due(), "nuova-deviazione", dev(dal, al), r).m;
}
const PacchettoInMemoria& marzo() {
    static const PacchettoInMemoria m = con_deviazione("2027-03-01", "2027-03-19");
    return m;
}

// Il rifiuto: nel file la versione al posto della deviazione, e al contrario.
TEST(LineeTemporaneiComandi, UnPercorsoAManoNonSiPerde) {
    const PacchettoInMemoria versione = a_mano(marzo(), "CAL-CL-000001-D1", campo("date_tolte", {"2027-03-10"}));
    EXPECT_EQ(gira(versione, "2027-03-10"), "C-CL-000001");
    std::string e = errore(versione, "interrompi-corse", ferma("CL-000001", "2027-03-05", "2027-03-05"), {"motivo: Neve"});
    C_E(e, "K-ERR-076: Linee non scritte: nel calendario CAL-CL-000001-D1 c'era scritto a mano: date tolte 2027-03-10. Con questo comando si perderebbe: nel file il 2027-03-10 la corsa CL-000001 "
           "fa il percorso della versione, dopo farebbe la deviazione 1. Per scrivere quei giorni nel registro: ");
    // Al contrario: la deviazione vale solo il giovedi', e nel file fa anche un mercoledi'.
    const PacchettoInMemoria deviazione = a_mano(con_deviazione("2027-03-01", "2027-03-19", {"giorni: giovedi"}), "CAL-CL-000001-D1", campo("date_aggiunte", {"2027-03-10"}));
    EXPECT_EQ(gira(deviazione, "2027-03-10"), "C-CL-000001-D1");
    e = errore(deviazione, "interrompi-corse", ferma("CL-000001", "2027-03-15", "2027-03-15"), {"motivo: Neve"});
    C_E(e, "K-ERR-076: Linee non scritte: nel calendario CAL-CL-000001-D1 c'era scritto a mano: date aggiunte 2027-03-10. Con questo comando si perderebbe: nel file il 2027-03-10 la corsa CL-000001 "
           "fa la deviazione 1, dopo farebbe il percorso della versione. Per scrivere quei giorni nel registro: ");
    // Un comando che non riscrive quel calendario non si ferma, e quello che c'e' scritto a mano resta.
    const Passo altro = passo(versione, "nuova-deviazione", dev("2027-04-05", "2027-04-09"), kSalta);
    EXPECT_EQ(gira(altro.m, "2027-03-10"), "C-CL-000001");
}

// La versione in un giorno della deviazione: in mezzo, al bordo, tutti i giorni; il consiglio fino in fondo.
TEST(LineeTemporaneiComandi, IlConsiglioPerUnGiornoDellaVersione) {
    const auto tolte = [](const PacchettoInMemoria& m, const JsonDati& date) { return a_mano(m, "CAL-CL-000001-D1", campo("date_tolte", date)); };
    segui_il_consiglio(tolte(marzo(), {"2027-03-10"}), {kCorreggi1 + "\"al: 2027-03-09\"", kNuova + "2027-03-11 --al 2027-03-19" + kStesse}, "in mezzo");
    segui_il_consiglio(tolte(marzo(), {"2027-03-01"}), {kCorreggi1 + "\"dal: 2027-03-02\""}, "il primo");
    segui_il_consiglio(tolte(marzo(), {"2027-03-19"}), {kCorreggi1 + "\"al: 2027-03-18\""}, "l'ultimo");
    segui_il_consiglio(tolte(marzo(), {"2027-03-01", "2027-03-10", "2027-03-11", "2027-03-19"}),
                       {kCorreggi1 + "\"dal: 2027-03-02\", \"al: 2027-03-09\"", kNuova + "2027-03-12 --al 2027-03-18" + kStesse}, "il primo, due in mezzo, l'ultimo");
    // Comincia di sabato: il primo giorno in cui gira e' lunedi'. Un pezzo senza nessun giorno non si consiglia, il comando lo rifiuterebbe.
    segui_il_consiglio(tolte(con_deviazione("2027-02-27", "2027-03-21"), {"2027-03-01"}), {kCorreggi1 + "\"dal: 2027-03-02\""}, "il primo in cui gira");
    segui_il_consiglio(tolte(con_deviazione("2027-02-27", "2027-03-21"), {"2027-03-19"}), {kCorreggi1 + "\"al: 2027-03-18\""}, "l'ultimo in cui gira");
    segui_il_consiglio(tolte(con_deviazione("2027-03-06", "2027-03-08"), {"2027-03-08"}), {"kzero togli-deviazione --corsa CL-000001 --deviazione 1 (non le resta nessun giorno)"}, "l'unico",
                       "2027-03-05", "2027-03-06");
    // Aperta: la seconda meta' resta aperta.
    segui_il_consiglio(tolte(con_deviazione("2027-03-01", ""), {"2027-03-10"}), {kCorreggi1 + "\"al: 2027-03-09\"", kNuova + "2027-03-11, senza --al," + kStesse}, "aperta");
    // Con i giorni scritti: anche la seconda meta'.
    segui_il_consiglio(tolte(con_deviazione("2027-03-01", "2027-03-19", {"giorni: mercoledi, venerdi"}), {"2027-03-10"}),
                       {kCorreggi1 + "\"al: 2027-03-09\"", kNuova + "2027-03-11 --al 2027-03-19 con \"giorni: mercoledi, venerdi\" e" + kStesse.substr(4)}, "con i giorni");
    // Tutti i mercoledi': basta scrivere i giorni, senza dividerla in quattro.
    segui_il_consiglio(tolte(marzo(), {"2027-03-03", "2027-03-10", "2027-03-17"}), {kCorreggi1 + "\"giorni: lunedi, martedi, giovedi, venerdi\""}, "tutti i mercoledi'");
}
// Al contrario, la deviazione in un giorno della versione: attaccato la allunga, staccato ne vuole un'altra di quel giorno.
TEST(LineeTemporaneiComandi, IlConsiglioPerUnGiornoDellaDeviazione) {
    const auto aggiunte = [](const PacchettoInMemoria& m, const JsonDati& date) { return a_mano(m, "CAL-CL-000001-D1", campo("date_aggiunte", date)); };
    segui_il_consiglio(aggiunte(marzo(), {"2027-03-22"}), {kCorreggi1 + "\"al: 2027-03-22\""}, "il primo giorno dopo");   // lunedi', dopo un venerdi'
    segui_il_consiglio(aggiunte(marzo(), {"2027-02-26"}), {kCorreggi1 + "\"dal: 2027-02-26\""}, "l'ultimo giorno prima");
    segui_il_consiglio(a_mano(marzo(), "CAL-CL-000001-D1", campo("al", "2027-03-26")), {kCorreggi1 + "\"al: 2027-03-26\""}, "\"al\" cambiato a mano");
    segui_il_consiglio(aggiunte(marzo(), {"2027-03-24"}), {kNuova + "2027-03-24 --al 2027-03-24" + kPresi}, "staccato");
    segui_il_consiglio(aggiunte(marzo(), {"2027-02-24", "2027-03-24", "2027-03-25"}), {kNuova + "2027-02-24 --al 2027-02-24" + kPresi, kNuova + "2027-03-24 --al 2027-03-25" + kPresi},
                       "staccati, prima e dopo");
    const PacchettoInMemoria giovedi = con_deviazione("2027-03-01", "2027-03-19", {"giorni: giovedi"});
    segui_il_consiglio(aggiunte(giovedi, {"2027-03-10"}), {kNuova + "2027-03-10 --al 2027-03-10" + kPresi}, "un altro giorno della settimana");
    segui_il_consiglio(aggiunte(giovedi, {"2027-03-25"}), {kCorreggi1 + "\"al: 2027-03-25\""}, "il giovedi' dopo");
    segui_il_consiglio(a_mano(giovedi, "CAL-CL-000001-D1", campo("giorni", {"mercoledi", "giovedi"})), {kCorreggi1 + "\"giorni: mercoledi, giovedi\""}, "\"giorni\" cambiato a mano");
    // Una data aggiunta nel registro nel mezzo: allungarla cambierebbe anche quella domenica, quindi la deviazione non si allunga.
    const PacchettoInMemoria fiera = passo(marzo(), "aggiungi-date-corsa", date("2027-03-21"), {"motivo: Fiera"}).m;
    segui_il_consiglio(aggiunte(fiera, {"2027-03-22"}), {kNuova + "2027-03-22 --al 2027-03-22" + kPresi}, "una domenica aggiunta in mezzo");
    // Anche il calendario della versione ha una scritta a mano che non c'entra (una domenica): il primo passo lo riscrive, e non deve fermarsi per il 24, che e' il
    // giorno che sta scrivendo.
    segui_il_consiglio(aggiunte(a_mano(marzo(), "CAL-CL-000001", campo("date_tolte", {"2027-05-02"})), {"2027-03-24"}), {kNuova + "2027-03-24 --al 2027-03-24" + kPresi},
                       "tutti e due i calendari a mano");
    // Insieme: prima il giorno preso (se no andrebbe perso), poi la deviazione divisa.
    segui_il_consiglio(a_mano(marzo(), "CAL-CL-000001-D1",
                              [](JsonDati& c) {
                                  c["date_tolte"] = {"2027-03-10"};
                                  c["date_aggiunte"] = {"2027-03-24"};
                              }),
                       {kNuova + "2027-03-24 --al 2027-03-24" + kPresi, kCorreggi1 + "\"al: 2027-03-09\"", kNuova + "2027-03-11 --al 2027-03-19" + kStesse}, "uno preso e uno lasciato");
    // Il pezzo con i giorni presi a mano resta lui la deviazione 1: accorciandola prima, quei giorni andrebbero persi.
    segui_il_consiglio(a_mano(marzo(), "CAL-CL-000001-D1",
                              [](JsonDati& c) {
                                  c["date_tolte"] = {"2027-03-10"};
                                  c["al"] = "2027-03-23";
                              }),
                       {kCorreggi1 + "\"dal: 2027-03-11\", \"al: 2027-03-23\"", kNuova + "2027-03-01 --al 2027-03-09" + kStesse}, "allungata e divisa");
    // Giorni presi prima e dopo, e uno lasciato in mezzo: quelli presi dal pezzo che non resta si scrivono a parte, prima.
    segui_il_consiglio(a_mano(marzo(), "CAL-CL-000001-D1",
                              [](JsonDati& c) {
                                  c["date_tolte"] = {"2027-03-10"};
                                  c["date_aggiunte"] = {"2027-02-26", "2027-03-22"};
                              }),
                       {kNuova + "2027-03-22 --al 2027-03-22" + kPresi, kCorreggi1 + "\"dal: 2027-02-26\", \"al: 2027-03-09\"", kNuova + "2027-03-11 --al 2027-03-21" + kStesse},
                       "presi ai due bordi, lasciato in mezzo");
}

// Il primo passo di quel caso, da solo: lo stesso percorso del file passa, e l'uscita dice che per ora la corsa risulta due volte; un percorso diverso no.
TEST(LineeTemporaneiComandi, UnGiornoAManoSiScriveSoloConIlSuoPercorso) {
    const PacchettoInMemoria m = a_mano(a_mano(marzo(), "CAL-CL-000001-D1", campo("date_aggiunte", {"2027-03-24"})), "CAL-CL-000001", campo("date_tolte", {"2027-05-02"}));
    const Passo p = passo(m, "nuova-deviazione", dev("2027-03-24", "2027-03-24"), kPiuPresto);
    C_E(p.uscita, "Finche' non si riscrive anche il calendario dove quei giorni sono scritti a mano, la corsa CL-000001 risulta due volte, con lo stesso percorso, il 2027-03-24.");
    const std::string e = errore(m, "nuova-deviazione", dev("2027-03-24", "2027-03-24"), kAncoraPrima);
    C_E(e, "K-ERR-076");
    C_E(e, "nel file il 2027-03-24 la corsa CL-000001 fa la deviazione 1, dopo girerebbe due volte");
}

// Due deviazioni vicine, e nel file un giorno passa dall'una all'altra: chi lo lascia si corregge prima, se no lo prenderebbero in due.
TEST(LineeTemporaneiComandi, IlConsiglioTraDueDeviazioni) {
    const std::string correggi2 = "kzero correggi-deviazione --corsa CL-000001 --deviazione 2 con ", stesse2 = " con lo stesso motivo e le stesse modifiche della deviazione 2";
    const PacchettoInMemoria m = passo(marzo(), "nuova-deviazione", dev("2027-03-20", "2027-04-09"), kAncoraPrima).m;
    const auto passa = [&](const char* g) { return a_mano(a_mano(m, "CAL-CL-000001-D1", campo("date_aggiunte", {g})), "CAL-CL-000001-D2", campo("date_tolte", {g})); };
    segui_il_consiglio(passa("2027-03-22"), {correggi2 + "\"dal: 2027-03-23\"", kCorreggi1 + "\"al: 2027-03-22\""}, "attaccato");
    segui_il_consiglio(passa("2027-03-24"), {correggi2 + "\"al: 2027-03-23\"", kNuova + "2027-03-24 --al 2027-03-24" + kPresi, kNuova + "2027-03-25 --al 2027-04-09" + stesse2}, "staccato");
    // La seconda vale solo il martedi', e l'8 dicembre (festa, non gira) e' suo: la prima non puo' allungarsi fin dopo.
    PacchettoInMemoria f = passo(con_deviazione("2026-12-01", "2026-12-07"), "nuova-deviazione", dev("2026-12-08", "2026-12-29"), {kAncoraPrima[0], kAncoraPrima[1], "giorni: martedi"}).m;
    f = a_mano(f, "CAL-CL-000001-D1", campo("date_aggiunte", {"2026-12-09"}));
    segui_il_consiglio(f, {kNuova + "2026-12-09 --al 2026-12-09" + kPresi}, "una festa di un'altra in mezzo", "2026-12-03", "2026-12-03");
}

// Il comando corregge proprio quella deviazione: i passi danno gia' il periodo che chiedeva, e ripeterlo metterebbe due deviazioni sullo stesso giorno.
TEST(LineeTemporaneiComandi, IlConsiglioAlPostoDelComando) {
    const PacchettoInMemoria m = a_mano(marzo(), "CAL-CL-000001-D1", campo("date_tolte", {"2027-03-10"}));
    std::map<Day, std::string> atteso = percorsi(m);
    const std::string lei = atteso.at(giorno("2027-03-19"));
    for (const char* g : {"2027-03-22", "2027-03-23", "2027-03-24", "2027-03-25", "2027-03-26"}) atteso.at(giorno(g)) = lei;   // quello che chiede il comando
    Consiglio c = consiglio(errore(m, "correggi-deviazione", quale(1), {"al: 2027-03-26", "motivo: Lavori piu' lunghi"}));
    EXPECT_FALSE(c.ripetere);
    ASSERT_EQ(c.comandi, (std::vector<std::string>{kCorreggi1 + "\"al: 2027-03-09\", gli altri valori di questo comando", kNuova + "2027-03-11 --al 2027-03-26" + kStesse}));
    PacchettoInMemoria x = m;
    for (const std::string& comando : c.comandi) x = esegui(x, comando, {"motivo: Lavori piu' lunghi", kPiuPresto[1]}, {"motivo: Lavori piu' lunghi"});
    EXPECT_EQ(percorsi(x), atteso);
    for (const JsonDati& d : corsa_json(x).at("deviazioni")) EXPECT_EQ(d.at("motivo"), "Lavori piu' lunghi");
    a_posto(x, "corretta");
    // Chiudere una deviazione aperta, quando il file la fa finire un giorno prima.
    const PacchettoInMemoria aperta = a_mano(con_deviazione("2027-03-01", ""), "CAL-CL-000001-D1", campo("date_tolte", {"2027-03-19"}));
    atteso = percorsi(aperta);
    for (auto& [d, cosa] : atteso)
        if (d > giorno("2027-03-19")) cosa = atteso.at(giorno("2027-02-26"));
    c = consiglio(errore(aperta, "chiudi-deviazione", quale(1, "2027-03-19")));
    EXPECT_FALSE(c.ripetere);
    ASSERT_EQ(c.comandi, (std::vector<std::string>{kCorreggi1 + "\"al: 2027-03-18\""}));
    EXPECT_EQ(percorsi(esegui(aperta, c.comandi.front(), kPiuPresto)), atteso);
    // Toglierla, quando nel file fa anche un giorno della versione: quel giorno vuole una deviazione sua, poi si toglie.
    const PacchettoInMemoria in_piu = a_mano(marzo(), "CAL-CL-000001-D1", campo("date_aggiunte", {"2027-03-24"}));
    c = consiglio(errore(in_piu, "togli-deviazione", quale(1)));
    EXPECT_TRUE(c.ripetere);
    ASSERT_EQ(c.comandi, (std::vector<std::string>{kNuova + "2027-03-24 --al 2027-03-24" + kPresi}));
    x = passo(esegui(in_piu, c.comandi.front(), kPiuPresto), "togli-deviazione", quale(1)).m;
    EXPECT_EQ(gira(x, "2027-03-10"), "C-CL-000001");
    EXPECT_EQ(gira(x, "2027-03-24"), "C-CL-000001-D2");
    a_posto(x, "tolta");
}

// Uno per uno: i giorni ai due bordi della deviazione (dentro e fuori), quelli accanto a un fine settimana, uno lontano e uno dopo una festa. Sempre in fondo.
TEST(LineeTemporaneiComandi, IlConsiglioGiornoPerGiorno) {
    const Cambia neve = ferma("CL-000001", "2027-03-05", "2027-03-05");
    for (const char* g : {"2027-02-25", "2027-02-26", "2027-03-01", "2027-03-02", "2027-03-08", "2027-03-12", "2027-03-15", "2027-03-18", "2027-03-19", "2027-03-22", "2027-03-23", "2027-03-30"}) {
        SCOPED_TRACE(g);
        const PacchettoInMemoria m = a_mano(marzo(), "CAL-CL-000001-D1", campo(gira(marzo(), g) == "C-CL-000001" ? "date_aggiunte" : "date_tolte", {g}));
        std::map<Day, std::string> nel_file = percorsi(m);
        nel_file.erase(giorno("2027-03-05"));
        PacchettoInMemoria x = m;
        for (const std::string& comando : consiglio(errore(m, "interrompi-corse", neve, {"motivo: Neve"})).comandi) x = esegui(x, comando, kPiuPresto);
        EXPECT_EQ(percorsi(passo(x, "interrompi-corse", neve, {"motivo: Neve"}).m), nel_file);
    }
}

// Un giorno fermo a mano (nel calendario della versione e in quello della deviazione) e uno della versione: l'interruzione va scritta quando la deviazione e' gia'
// accorciata, e il resto della deviazione dopo. Prima di cosi' ogni comando perderebbe uno dei due giorni.
TEST(LineeTemporaneiComandi, IlConsiglioConAncheUnInterruzione) {
    PacchettoInMemoria m = a_mano(marzo(), "CAL-CL-000001-D1", campo("date_tolte", {"2027-03-10", "2027-03-16"}));
    m = a_mano(m, "CAL-CL-000001", campo("date_tolte", {"2027-03-16"}));
    std::map<Day, std::string> nel_file = percorsi(m);
    const std::string e = errore(m, "interrompi-corse", ferma("CL-000001", "2027-03-05", "2027-03-05"), {"motivo: Neve"});
    C_E(e, "nel file la corsa CL-000001 non gira il 2027-03-16: scriverlo come interruzione (kzero interrompi-corse --corse CL-000001 --dal 2027-03-16 --al 2027-03-16)");
    const Consiglio c = consiglio(e);
    ASSERT_EQ(c.comandi, (std::vector<std::string>{kCorreggi1 + "\"al: 2027-03-09\"", "quello che e' detto sopra per gli altri giorni", kNuova + "2027-03-11 --al 2027-03-19" + kStesse}));
    PacchettoInMemoria x = esegui(m, c.comandi[0], kPiuPresto);
    x = passo(x, "interrompi-corse", ferma("CL-000001", "2027-03-16", "2027-03-16"), {"motivo: Neve"}).m;
    x = esegui(x, c.comandi[2], kPiuPresto);
    x = passo(x, "interrompi-corse", ferma("CL-000001", "2027-03-05", "2027-03-05"), {"motivo: Neve"}).m;
    nel_file.erase(giorno("2027-03-05"));
    EXPECT_EQ(percorsi(x), nel_file);
    a_posto(x, "con l'interruzione");
}

// Correzioni del K-046, E2 a): nel file la corsa girava due volte. Non ci si ferma, ma l'uscita dice in quali giorni e cosa fa adesso.
TEST(LineeTemporaneiComandi, NelFileGiravaDueVolte) {
    const PacchettoInMemoria m = a_mano(marzo(), "CAL-CL-000001", [](JsonDati& c) { c.erase("toglie"); });
    EXPECT_THROW(gira(m, "2027-03-10"), std::logic_error);   // due volte
    const Passo p = passo(m, "nuova-deviazione", dev("2027-04-05", "2027-04-09"), kSalta);
    C_E(p.uscita, "Nel file la corsa CL-000001 girava due volte dal 2027-03-01 al 2027-03-19 (15 giorni): adesso una volta sola, e fa la deviazione 1.");
    NON_C_E(p.uscita, "fa lo stesso di prima");
    a_posto(p.m, "una volta sola");
    // Un giorno solo della versione, fatto anche dalla deviazione: adesso fa la versione.
    const auto due_volte = campo("date_aggiunte", {"2027-03-24"});
    const PacchettoInMemoria uno = a_mano(a_mano(marzo(), "CAL-CL-000001-D1", due_volte), "CAL-CL-000001", due_volte);
    const Passo q = passo(uno, "interrompi-corse", ferma("CL-000001", "2027-03-05", "2027-03-05"), {"motivo: Neve"});
    C_E(q.uscita, "Nel file la corsa CL-000001 girava due volte il 2027-03-24: adesso una volta sola, e fa il percorso della versione.");
    a_posto(q.m, "la versione");
    // Tre insieme il 10 marzo, che e' della deviazione 1: la versione e la deviazione 2 a mano. Il comando riscrive solo il calendario della versione: restano in due.
    PacchettoInMemoria tre = passo(marzo(), "nuova-deviazione", dev("2027-05-03", "2027-05-07"), kAncoraPrima).m;
    for (const char* k : {"CAL-CL-000001", "CAL-CL-000001-D2"}) tre = a_mano(tre, k, campo("date_aggiunte", {"2027-03-10"}));
    C_E(passo(tre, "nuova-deviazione", dev("2027-04-05", "2027-04-09"), kSalta).uscita, "girava due volte il 2027-03-10: adesso gira ancora due volte.");
}

// E2 b): le giornate contate seguono il registro; se nel file la corsa era gia' ferma, o girava gia', per chi viaggia non cambia niente, e l'uscita lo dice.
TEST(LineeTemporaneiComandi, NelFileEraGiaFerma) {
    const PacchettoInMemoria m = a_mano(due(), "CAL-CL-000001", campo("sospensioni", JsonDati::array({{{"dal", "2027-03-10"}, {"al", "2027-03-12"}, {"motivo", "Neve sul passo"}}})));
    const Passo p = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-10", "2027-03-12"), {"motivo: Neve"});
    C_E(p.uscita, "Non gira piu': 3 giornate, dal 2027-03-10 al 2027-03-12.");
    C_E(p.uscita, "Nel file la corsa CL-000001 era gia' ferma il 2027-03-10, 2027-03-11, 2027-03-12: le giornate contate seguono il registro, ma per chi viaggia in quei giorni non cambia niente.");
    NON_C_E(p.uscita, "fa lo stesso di prima");
    // Un giorno in piu' di quelli scritti a mano: la riga dice solo quelli.
    const Passo q = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-09", "2027-03-12"), {"motivo: Neve"});
    C_E(q.uscita, "Non gira piu': 4 giornate");
    C_E(q.uscita, "era gia' ferma il 2027-03-10, 2027-03-11, 2027-03-12:");
    // Insieme a un giorno a mano in cui non cambia niente: il 16 marzo, che resta scritto nel calendario della deviazione.
    PacchettoInMemoria due_cose = a_mano(marzo(), "CAL-CL-000001", campo("date_tolte", {"2027-04-07"}));
    due_cose = a_mano(due_cose, "CAL-CL-000001-D1", campo("date_tolte", {"2027-03-16"}));
    const Passo r = passo(due_cose, "interrompi-corse", ferma("CL-000001", "2027-04-07", "2027-04-07"), {"motivo: Neve"});
    C_E(r.uscita, "era gia' ferma il 2027-04-07: le giornate contate seguono il registro, ma per chi viaggia in quei giorni non cambia niente. Negli altri giorni scritti a mano fa lo stesso di prima.");
    EXPECT_EQ(gira(r.m, "2027-03-16"), "C-CL-000001");
}
TEST(LineeTemporaneiComandi, NelFileGiravaGia) {
    const PacchettoInMemoria m = a_mano(due(), "CAL-CL-000001", campo("date_aggiunte", {"2027-03-14"}));
    const Passo p = passo(m, "aggiungi-date-corsa", date("2027-03-14"), {"motivo: Fiera"});
    C_E(p.uscita, "Giornate che cambiano: 1 giornata, il 2027-03-14.");
    C_E(p.uscita, "Nel file la corsa CL-000001 faceva gia' il percorso della versione il 2027-03-14: le giornate contate seguono il registro, ma per chi viaggia in quei giorni non cambia niente.");
    NON_C_E(p.uscita, "fa lo stesso di prima");
    // Lo stesso comando cambia anche l'orario: per chi viaggia qualcosa cambia, e non dice di no.
    const PacchettoInMemoria lunga = a_mano(marzo(), "CAL-CL-000001-D1", campo("al", "2027-03-22"));
    const Passo q = passo(lunga, "correggi-deviazione", quale(1), {"al: 2027-03-22", "orario: F-STAZIONE 05:50"});
    C_E(q.uscita, "Nel file la corsa CL-000001 faceva gia' la deviazione 1 il 2027-03-22: adesso con il contenuto nuovo.");
    NON_C_E(q.uscita, "non cambia niente");
}

// kzero linee: deviazioni sotto la versione, interruzioni e date sotto la corsa, quello che e' aperto, le giornate vere.
TEST(LineeTemporaneiComandi, LElenco) {
    PacchettoInMemoria m = passo(due(), "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta).m;
    m = passo(m, "nuova-deviazione", dev("2027-05-03"), {"motivo: Ponte chiuso", "orario: F-STAZIONE 05:55"}).m;
    m = passo(m, "interrompi-corse", ferma("CL-000001", "2026-10-14", "2026-10-20"), {"motivo: Neve"}).m;
    m = passo(m, "interrompi-corse", ferma("CL-000001", "2027-06-07", "", "azienda"), {"motivo: Sciopero"}).m;
    m = passo(m, "aggiungi-date-corsa", date("2026-10-11;2026-09-27"), {"motivo: Fiera"}).m;
    const std::string t = elenco(m);
    C_E(t, "    Deviazione 1, dal 2026-10-05 al 2026-10-16 (Lavori a Castelrovo): 06:03 F-STAZIONE - 06:27 F-PRADELLO; km pieni 13,5, km vuoti 0; 8 giornate, piu' 3 interrotte; corsa C-CL-000001-D1.");
    C_E(t, "    Deviazione 2, dal 2027-05-03 APERTA, adesso vale fino al 2027-06-10 (Ponte chiuso)");
    C_E(t, "    Interruzione dal 2026-10-14 al 2026-10-20, decisa da una causa esterna (Neve): 5 giornate nel periodo del pacchetto.");
    C_E(t, "    Interruzione dal 2027-06-07 APERTA, adesso vale fino al 2027-06-10, decisa dall'azienda (Sciopero): 4 giornate");
    C_E(t, "    Data aggiunta 2026-10-11 (Fiera): fa la deviazione 1.");
    C_E(t, "    Data aggiunta 2026-09-27 (Fiera): fa il percorso della versione 1.");
    const JsonDati j = JsonDati::parse(elenco(m, {}, true));
    EXPECT_EQ(j.at("schema_versione"), 2);
    const JsonDati& v = j.at("linee").at(0).at("corse").at(0);
    const int senza = JsonDati::parse(elenco(due(), {}, true)).at("linee").at(0).at("corse").at(0).at("giornate_nel_periodo").get<int>();
    EXPECT_EQ(v.at("giornate_nel_periodo"), senza + 2 - 9);   // le due domeniche in piu', i nove giorni interrotti in meno
    EXPECT_EQ(v.at("giornate_interrotte"), 9);
    EXPECT_EQ(v.at("deviazioni").at(0).at("giornate_nel_periodo"), 8);   // 10 giorni, meno 3 interrotti, piu' la domenica
    EXPECT_TRUE(v.at("deviazioni").at(1).at("al").is_null());
    EXPECT_EQ(v.at("deviazioni").at(1).at("vale_fino_al"), "2027-06-10");
    EXPECT_EQ(j.at("linee").at(0).at("interruzioni").at(1).at("decisa_da"), "azienda");
    EXPECT_EQ(j.at("linee").at(0).at("date_aggiunte").at(1).at("come"), "deviazione");
    // Una linea che gira solo in giorni tutti interrotti non "gira nel periodo".
    const PacchettoInMemoria ferma_tutto = passo(due(), "interrompi-corse", ferma("CL-000001;CL-000002", "2026-09-14"), {"motivo: Frana"}).m;
    EXPECT_EQ(JsonDati::parse(elenco(ferma_tutto, {}, true)).at("linee").at(0).at("stato"), "non_gira_nel_periodo");
}

// Assegnazioni del singolo giorno, blocchi e modo delle corse da guardare per una deviazione.
TEST(LineeTemporaneiComandi, GliAltriCheLaUsano) {
    PacchettoInMemoria m = con_turno(due(), "T-LN", {"C-CL-000001"});
    cambia(m, "assegnazioni.json", [](JsonDati& d) {
        d["assegnazioni"].push_back({{"data", "2026-10-07"}, {"turno", "T-LN"}, {"persona", "P-LN"}, {"mezzo", "ALFA-01"}});
        d["assegnazioni"].push_back({{"data", "2026-10-21"}, {"turno", "T-LN"}, {"persona", "P-LN"}, {"mezzo", "ALFA-01"}});
    });
    const Passo p = passo(m, "nuova-deviazione", dev("2026-10-05", "2026-10-16"), kSalta);
    C_E(p.uscita, "il turno T-LN ha assegnazioni del singolo giorno in cui la corsa fa la deviazione 1 (2026-10-07): controllare persona e mezzo");
    const Passo i = passo(m, "interrompi-corse", ferma("CL-000001", "2026-10-19", "2026-10-23"), {"motivo: Neve"});
    C_E(i.uscita, "il turno T-LN ha assegnazioni del singolo giorno in cui la corsa C-CL-000001 non c'e' (2026-10-21): controllare che il turno ci sia ancora");
}
