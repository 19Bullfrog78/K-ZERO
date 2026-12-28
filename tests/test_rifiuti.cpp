// K-Zero - i messaggi dei rifiuti e i dati protetti (K-046, D1; la regola e' in src/api/rifiuti.hpp): un dato della cassaforte che non e' nell'ingresso del
// comando si dice solo con l'opzione della sua classe, in anteprima e con --scrivi allo stesso modo; senza, o con l'opzione sbagliata, la frase senza il
// dato, che dice come vederlo. Ogni rifiuto che ne nominava uno ha il suo caso, con le quattro combinazioni delle opzioni. Sabotaggio, uno per
// messaggio: il dato detto senza l'opzione. Dati inventati.
#include <gtest/gtest.h>

#include "comandi_prove.hpp"
#include "finestre_prove.hpp"
#include "legami_prove.hpp"

using namespace kzero;
using namespace kzero::prove;

namespace {

struct Caso {
    std::string nome;
    std::function<PacchettoInMemoria()> base;
    Righe argomenti, righe;       // argomenti: il comando, poi @P la cartella
    std::string codice;
    std::string dato;             // si vede solo con le opzioni giuste
    std::string senza;            // la frase senza il dato
    bool personali = false, particolari = true;   // le opzioni che servono
    bool opzioni = true;          // falso: il comando non le ha, e il dato non si vede mai
};
void PrintTo(const Caso& c, std::ostream* o) { *o << c.nome; }

Righe con(Righe a, const char* data = "2026-09-12") {
    a.insert(a.end(), {"--riferimento", "mail di prova", "--data", data});
    return a;
}
const Righe kConsegna = {"verso: ritorno", "luogo: casa", "documento: modulo di prova", "autorizzata da: genitore di prova"};
PacchettoInMemoria consegna(const PacchettoInMemoria& m, const char* dal, const char* al, const Righe& righe = kConsegna) {
    kzero::api::Parametri p = persone::par("telefonata (prova)", "2026-09-12");
    p.persona = "PT-000001";
    p.dal = day_from_text(dal);
    p.al = day_from_text(al);
    return persone::passo(m, "consegna-persona", p, righe).m;
}
PacchettoInMemoria con_consegna() { return consegna(persone::letto(), "2026-09-14", "2026-12-22"); }
const Righe kDeroga = {"giorni: lunedi", "dalle: 09:30", "alle: 09:45", "motivo: terapia (inventato)", "autorizzata da: genitore di prova"};
PacchettoInMemoria con_deroga() {
    kzero::api::Parametri p = persone::par("telefonata (prova)", "2026-09-12");
    p.scheda = "SP-000001";
    p.dal = day_from_text("2026-09-14");
    p.al = day_from_text("2026-12-21");
    return persone::passo(finestre::letto(), "deroga-persona", p, kDeroga).m;
}
// Un punto fuori casa al ritorno con il documento e, con "consegna: nessuno", l'eccezione alla consegna legata.
PacchettoInMemoria con_punto(bool eccezione) {
    kzero::api::Parametri p = legami::par();
    p.persona = "PT-000001";
    p.dal = day_from_text("2026-09-14");
    p.al = day_from_text("2027-06-12");
    Righe r = {"verso: ritorno", "luogo: F-CASTELROVO-ALTO", "giorni: mercoledi", "documento: modulo di prova", "autorizzata da: genitore di prova"};
    if (eccezione) r.push_back("consegna: nessuno");
    return legami::passo(legami::base(), "punto-persona", p, r).m;
}
PacchettoInMemoria cambiato(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}
// L'eccezione legata al punto comincia dopo il punto (cambiata a mano: i comandi la scrivono con le date del punto).
PacchettoInMemoria con_eccezione_dopo() {
    return cambiato(con_punto(true), "schede_persona.json", [](JsonDati& d) { d.at("consegne").at(0)["dal"] = "2026-11-04"; });
}
PacchettoInMemoria omonimo_legato() {   // NERI MARCO va nella scuola del centro diurno, un luogo sensibile
    return punti::con_elenco(punti::pacchetto_k027(), [](ClientList& l, const Package&) { punti::utente(l, "NERI MARCO").school.code = "SC-CENTRO"; });
}
const Righe kSchedaConDisabili = {"nome: Prova", "verso: andata", "scuole: SC-INFANZIA", "periodo: 2026-11-23 2027-06-12", "cadenza: giorni_segnati", "giorni: lunedi, martedi",
                                  "calendario: CAL-SCUOLA", "tipo: disabili / disabili", "liberta: fissa", "disabili: 3", "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0",
                                  "fermata: 07:50 / SC-INFANZIA / scende 4 / km 6,5"};
PacchettoInMemoria ditta_con_disabili() {
    kzero::api::Parametri p = ditta::par("proposta (prova)", "2026-11-20");
    p.contratto = "CT-COMUNE";
    return ditta::passo(ditta::base(), "nuova-scheda-ditta", p, kSchedaConDisabili).m;
}
PacchettoInMemoria committente_con_disabili() {
    return cambiato(ditta::base(), "schede_servizi.json", [](JsonDati& d) {
        d["schema_versione"] = 4;
        for (JsonDati& s : d.at("schede"))
            if (s.at("codice") == "SCH-4000912-1") s.at("versioni").back().at("scheda")["disabili"] = 2;
    });
}

std::vector<Caso> casi() {
    const std::string dato_q = "e' un dato particolare: si vede con --includi-dati-particolari, qui o in kzero schede-persona)";
    const std::string disabili = "i disabili sono piu' delle persone a bordo", poche = "le persone a bordo sono poche per un dato gia' scritto sulla scheda (quale e' un dato particolare";
    std::vector<Caso> v = {
        {"consegna_sovrapposta", con_consegna, con({"consegna-persona", "@P", "--persona", "PT-000001", "--dal", "2026-11-01", "--al", "2027-01-22"}), kConsegna, "K-ERR-069",
         "dal 2026-09-14 al 2026-12-22", "che si sovrappone (quando vale " + dato_q},
        {"consegna_fino_al_prima", con_consegna, con({"consegna-persona", "@P", "--persona", "PT-000001", "--dal", "2026-09-14", "--fino-al", "2026-09-10"}), {"verso: ritorno"},
         "K-ERR-069", "primo giorno dell'eccezione (2026-09-14)", "primo giorno dell'eccezione (quale giorno " + dato_q},
        {"consegna_fino_al_dopo", con_consegna, con({"consegna-persona", "@P", "--persona", "PT-000001", "--dal", "2026-09-14", "--fino-al", "2027-05-01"}), {"verso: ritorno"},
         "K-ERR-069", "ultimo giorno (2026-12-22)", "ultimo giorno (quale giorno " + dato_q},
        {"consegna_quante", [] {
             return consegna(con_consegna(), "2026-09-14", "2026-12-22", {"verso: ritorno", "luogo: F-PRADELLO", "documento: modulo di prova", "autorizzata da: genitore di prova"});
         }, con({"consegna-persona", "@P", "--persona", "PT-000001", "--dal", "2026-09-14", "--togli"}), {"verso: ritorno"}, "K-ERR-069", "ci sono 2 eccezioni",
         "serve anche la riga \"luogo: ...\" (quali eccezioni alla consegna ci sono " + dato_q},
        {"deroga_sovrapposta", con_deroga, con({"deroga-persona", "@P", "--scheda", "SP-000001", "--dal", "2026-11-02", "--al", "2027-01-21"}), kDeroga, "K-ERR-070",
         "il lunedi, dal 2026-09-14 al 2026-12-21", "che si sovrappone (quando vale " + dato_q},
        {"orario_deroga_finita", con_deroga, con({"orario-persona", "@P", "--scheda", "SP-000001", "--dal", "2026-12-22"}), {"lunedi: 09:40"}, "K-ERR-071",
         "o una nuova dopo quella finita il 2026-12-21", "(se una deroga lo ammetteva prima " + dato_q},
        {"punto_nuovo_stesso_luogo", [] {
             return consegna(legami::base(), "2026-10-05", "2026-12-22",
                             {"verso: ritorno", "luogo: F-CASTELROVO-ALTO", "documento: modulo di prova", "autorizzata da: genitore di prova"});
         }, con({"punto-persona", "@P", "--persona", "PT-000001", "--dal", "2026-09-14", "--al", "2027-06-12"}),
         {"verso: ritorno", "luogo: F-CASTELROVO-ALTO", "documento: modulo di prova", "autorizzata da: genitore di prova", "consegna: nessuno"}, "K-ERR-073",
         "dal 2026-10-05 al 2026-12-22", "che si sovrappone (quando vale " + dato_q},
        {"punto_togli_con_eccezione", [] { return con_punto(true); }, con({"punto-persona", "@P", "--punto", "PU-000002", "--togli"}), {}, "K-ERR-073",
         "--dal 2026-09-14 --togli", "--dal GIORNO --togli, con \"verso: ritorno\") (da quando vale " + dato_q},
        {"punto_fino_al_con_eccezione_dopo", con_eccezione_dopo, con({"punto-persona", "@P", "--punto", "PU-000002", "--fino-al", "2026-10-31"}), {}, "K-ERR-073",
         "legata al punto comincia dopo il 2026-10-31", "legata al punto non si puo' accorciare cosi' (quando vale " + dato_q},
        {"punto_documento", [] { return con_punto(false); }, con({"punto-persona", "@P", "--punto", "PU-000002"}), {"documento: altro modulo", "autorizzata da: genitore di prova"},
         "K-ERR-073", "Il punto PU-000002 ha gia' il documento", "Il documento del punto PU-000002 non si puo' completare (se c'e' gia' " + dato_q},
        {"elenco_omonimo", [] { return punti::pacchetto_k027(); }, con({"aggiungi-in-elenco", "@P", "--profilo", "PR-CVA"}),
         {"nome: NERI MARCO", "scuola: Scuola primaria Valfonda", "stato: ATTIVO", "percorsi: AM/ALFA"}, "K-ERR-051", "quelli dell'utente U-000004",
         "quelli di un altro utente dell'elenco, anche di prima di una correzione a mano (quale e' un dato personale: si vede con --includi-dati-personali)", true, false},
        {"elenco_omonimo_cambia", [] { return punti::pacchetto_k027(); }, con({"cambia-in-elenco", "@P", "--utente-elenco", "U-000005"}), {"nome: NERI MARCO"}, "K-ERR-051",
         "quelli dell'utente U-000004", "quelli di un altro utente dell'elenco", true, false},
        {"elenco_omonimo_legato", omonimo_legato, con({"aggiungi-in-elenco", "@P", "--profilo", "PR-CVA"}),
         {"nome: NERI MARCO", "scuola: Centro diurno Il Faro", "stato: ATTIVO", "percorsi: AM/ALFA"}, "K-ERR-051", "quelli dell'utente U-000004",
         "quelli di un altro utente dell'elenco, anche di prima di una correzione a mano (quale e' un dato personale: si vede con --includi-dati-personali", true, true},
        {"ditta_disabili", ditta_con_disabili, con({"cambia-scheda-ditta", "@P", "--scheda", "SD-000001"}, "2026-11-20"), {"salgono: F-PRADELLO 2", "scendono: SC-INFANZIA 2"},
         "K-ERR-061", disabili, poche + ": si vede con --includi-dati-particolari)"},
        {"ditta_disabili_versione_nuova", [] {
             return ditta::stato(ditta::stato(ditta_con_disabili(), "SD-000001", "mandata", "2026-11-21"), "SD-000001", "respinta", "2026-11-22");
         }, con({"cambia-scheda-ditta", "@P", "--scheda", "SD-000001"}, "2026-11-23"), {"salgono: F-PRADELLO 2", "scendono: SC-INFANZIA 2"}, "K-ERR-061", disabili,
         poche + ": si vede con --includi-dati-particolari)"},
        {"ditta_copia_disabili", committente_con_disabili, con({"nuova-scheda-ditta", "@P", "--contratto", "CT-SCU", "--copia", "SCH-4000912-1"}, "2026-11-20"),
         {"fermata: 07:12 / F-LAGOBELLO / sale 1", "fermata: 07:40 / SC-INFANZIA / scende 1"}, "K-ERR-061", disabili,
         poche + ": si vede con --includi-dati-particolari, in kzero posti-liberi --scheda SCH-4000912-1)", false, true, false},
        {"persona_accompagnatore", [] { return persone::letto(); }, con({"cambia-scheda-persona", "@P", "--scheda", "SP-000001", "--dal", "2026-11-02"}),
         {"accompagnatore di: famiglia"}, "K-ERR-065", "sulla scheda non c'e'", "(\"accompagnatore: si\") (se la scheda ce l'ha " + dato_q},
    };
    return v;
}

class Rifiuti : public ::testing::TestWithParam<Caso> {};

}  // namespace

TEST_P(Rifiuti, IlDatoProtettoSoloConLaSuaOpzione) {
    const Caso& c = GetParam();
    Prova p(c.base());
    for (const bool scrivi : {false, true})
        for (const auto& [personali, particolari] : {std::pair<bool, bool>{false, false}, {true, false}, {false, true}, {true, true}}) {
            if (!c.opzioni && (personali || particolari)) continue;
            Righe a;
            for (const std::string& x : c.argomenti) a.push_back(x == "@P" ? p.base.string() : x);
            a.insert(a.end(), {"--utente", "A"});
            if (personali) a.push_back("--includi-dati-personali");
            if (particolari) a.push_back("--includi-dati-particolari");
            if (scrivi) a.insert(a.end(), {"--scrivi", p.base.string()});
            const std::string m = messaggio_dell_errore([&] { p.lancia(a, c.righe); });
            const std::string dove = c.nome + (scrivi ? ", --scrivi" : ", anteprima") + (personali ? " +personali" : "") + (particolari ? " +particolari" : "") + "\n" + m;
            EXPECT_EQ(m.substr(0, 9), c.codice) << dove;
            const bool vede = c.opzioni && (personali || !c.personali) && (particolari || !c.particolari);
            EXPECT_EQ(m.find(c.dato) != std::string::npos, vede) << "il dato \"" << c.dato << "\": " << dove;
            EXPECT_EQ(m.find(c.senza) != std::string::npos, !vede) << "la frase senza il dato \"" << c.senza << "\": " << dove;
        }
}
INSTANTIATE_TEST_SUITE_P(Messaggi, Rifiuti, ::testing::ValuesIn(casi()), [](const ::testing::TestParamInfo<Caso>& i) { return i.param.nome; });

// Un numero scritto nell'ingresso di questo comando si puo' dire anche senza opzioni: non svela niente.
TEST(RifiutiAltri, QuelloScrittoNellIngressoSiPuoDire) {
    const std::string detto = "i disabili sono piu' delle persone a bordo";
    {
        Prova p(ditta::base());
        Righe righe = kSchedaConDisabili;
        righe[9] = "disabili: 5";
        EXPECT_NE(messaggio_dell_errore([&] { p.lancia(con({"nuova-scheda-ditta", p.base.string(), "--contratto", "CT-COMUNE", "--utente", "A"}, "2026-11-20"), righe); }).find(detto),
                  std::string::npos);
    }
    Prova p(ditta_con_disabili());
    EXPECT_NE(messaggio_dell_errore([&] { p.lancia(con({"cambia-scheda-ditta", p.base.string(), "--scheda", "SD-000001", "--utente", "A"}, "2026-11-20"), {"disabili: 9"}); }).find(detto),
              std::string::npos);
}

// L'orario fuori dalla finestra: la stessa frase che una deroga finita ci sia o no, se non si sono chiesti i dati particolari.
TEST(RifiutiAltri, UnaDerogaFinitaNonSiCapisceDallaFrase) {
    std::string prima;
    for (const PacchettoInMemoria& m : {finestre::letto(), con_deroga()}) {
        Prova p(m);
        const std::string e = messaggio_dell_errore(
            [&] { p.lancia(con({"orario-persona", p.base.string(), "--scheda", "SP-000001", "--dal", "2026-12-22", "--utente", "A"}), {"lunedi: 09:40"}); });
        EXPECT_EQ(e.substr(0, 9), "K-ERR-071");
        EXPECT_TRUE(prima.empty() || e == prima) << e << "\n" << prima;
        prima = e;
    }
}
