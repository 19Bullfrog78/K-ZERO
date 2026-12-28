// K-Zero - prove dei comandi dei cambi temporanei delle linee (K-046, punto 2): nuova-deviazione, correggi-deviazione, chiudi-deviazione,
// togli-deviazione, interrompi-corse, correggi-interruzione, chiudi-interruzione, togli-interruzione, aggiungi-date-corsa, togli-date-corsa, e
// kzero linee. Sul pacchetto in memoria (linea_su); la cassaforte, il registro e i permessi li provano test_registro_comandi.cpp e le prove sul
// programma. Dati inventati.
//
// Il pacchetto: la linea 1 (B-C, lunedi' - venerdi', CL-000001) nel lotto LOTTO-A, la linea 2 fuori, la corsa del sabato CL-000002 che fa tutte e due.
#include <gtest/gtest.h>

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
