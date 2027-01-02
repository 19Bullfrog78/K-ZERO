// K-Zero - prove degli orari attorno alla corsa (K-049, punto 2): ci si ferma, si propone, si scrive solo con una conferma. Dati inventati (seguono_prove.hpp).
#include "orari_attorno.hpp"
#include "seguono_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const char* kDopo = "2027-03-02";
const std::string kFine = "; C-CL-000002 07:25-07:49; VUOTO 07:52-08:04", kVuoto = "; VUOTO 06:30-06:42";
const Cambia kDaMarzo = di_linea("CL-000001", "2027-03-01"), kDaMarzo3 = di_linea("CL-000003", "2027-03-01");

Passo nuova_ora(const PacchettoInMemoria& m, const std::string& ora, const Righe& altre = {}) { return comando(m, "cambia-corsa-linea", kDaMarzo, con({"orario: F-STAZIONE " + ora}, altre)); }
std::string no_ora(const PacchettoInMemoria& m, const std::string& ora, const Righe& altre = {}) { return no(m, "cambia-corsa-linea", kDaMarzo, con({"orario: F-STAZIONE " + ora}, altre)); }
// Quello che il turno fa quel giorno fino alla corsa compresa.
std::string inizio(const PacchettoInMemoria& m, const char* data, const std::string& turno = "T-PROVA") {
    const std::string t = cosa_fa(m, data, turno);
    const std::size_t i = t.find("C-CL-000001"), j = i == std::string::npos ? i : t.find(';', i);
    return t.substr(0, j);
}
// La proposta confermata, e le stesse ore scritte a mano: lo stesso turno.
PacchettoInMemoria come_proposto(const PacchettoInMemoria& m, const std::string& nome, const Cambia& f, const Righe& righe, const char* data = "2027-02-01") {
    const std::string e = no(m, nome, f, righe, data);
    C_E(e, "K-ERR-083: Linee e turni non scritti");
    C_E(e, "  Proposta: ");
    const PacchettoInMemoria si = comando(m, nome, f, con(righe, {"turni: come proposto"}), data).m;
    static const std::regex a_mano("Per altre ore: \"([^\"]*)\"");
    Righe altre = righe;
    for (std::sregex_iterator i(e.begin(), e.end(), a_mano), fine; i != fine; ++i) altre.push_back((*i)[1]);
    EXPECT_GT(altre.size(), righe.size()) << e;
    EXPECT_EQ(documento(comando(m, nome, f, altre, data).m, "turni.json"), documento(si, "turni.json")) << "le righe a mano non fanno lo stesso";
    senza_errori(si, "come proposto");
    return si;
}
// Senza --scrivi: le righe pronte sono per lo stesso comando.
std::string anteprima(const PacchettoInMemoria& m, const std::string& nome, const Cambia& f, const Righe& righe) {
    kzero::api::Parametri p = linee::par("2027-02-01");
    f(p);
    return kzero::api::linea_su(*kzero::api::trova_comando(nome), p, lettura(m), righe, false).uscita.uscita;
}
// Il turno di prova con un'attesa in fermata fino alla partenza.
PacchettoInMemoria con_attesa(const char* ore = "05:58-06:03", const char* tipo = "ATTESA") {
    return del_turno(mandato(), "correggi-turno", "--turno T-PROVA --versione 1", {std::string("aggiungi attivita: ") + tipo + " / F-STAZIONE / " + ore}).m;
}

}  // namespace

// 2b e 2c: il minimo dell'azienda e la proposta contando all'indietro. Sabotaggi: il minimo ignorato; la proposta scritta senza conferma; la presa lasciata indietro; la durata cambiata; la
// presa di sempre cambiata anche negli altri giorni.
TEST(OrariAttorno, IlMinimoDellAzienda) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const std::string e = no_ora(m, "05:59");
    EXPECT_EQ(e,
              "K-ERR-083: Linee e turni non scritti: la corsa cambia orario, e attorno a lei qualcosa non torna.\n"
              "Turno T-PROVA, dal 2027-03-01 al 2027-06-10 (72 giornate), con la corsa C-CL-000001-V2: alla prima fermata (F-STAZIONE, 05:59) resta 1 minuto, prima 5; il minimo dell'azienda e' 3.\n"
              "  Proposta: PRESA 05:38-05:48 (di solito 05:40-05:50), VUOTO 05:48-05:56 (di solito 05:50-05:58).\n"
              "  Per scriverla: \"turni: come proposto\".\n"
              "  Per altre ore: \"turno T-PROVA: orario: VUOTO 05:50 / 05:48-05:56\".\n"
              "  Per lasciare le ore di prima: \"margine: accettato\".\n"
              "  Se il turno non puo' farla: \"turno T-PROVA: non la fa\".\n"
              "Ripetere il comando con in piu' la riga scelta (una per turno). Niente e' cambiato.");
    const PacchettoInMemoria si = come_proposto(m, "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 05:59"});
    EXPECT_EQ(inizio(si, kDopo), "PRESA 05:38-05:48; VUOTO 05:48-05:56; C-CL-000001-V2 05:59-06:27");
    EXPECT_EQ(cosa_fa(si, "2027-02-26", "T-PROVA"), cosa_fa(mandato(), "2027-02-26", "T-PROVA"));
    EXPECT_EQ(inizio(si, kDopo, "T-ASSISTE"), "C-CL-000001-V2 05:59-06:27");
    // Accettato il minuto; e non fa.
    EXPECT_EQ(inizio(nuova_ora(m, "05:59", {"margine: accettato"}).m, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 05:59-06:27");
    EXPECT_EQ(inizio(nuova_ora(m, "05:59", {"turno T-PROVA: non la fa"}).m, kDopo).find("C-CL-000001"), std::string::npos);
    // L'uscita: le ore, i minuti, quello che si sposta.
    const std::string t = nuova_ora(m, "05:59", {"turni: come proposto"}).uscita;
    C_E(t, "      comincia alle 05:38 (prima 05:40), finisce alle 08:04; alla partenza delle 05:59 da F-STAZIONE 3 minuti, prima 5.\n"
           "      Solo in quei giorni: PRESA 05:38-05:48 (di solito 05:40-05:50), VUOTO 05:48-05:56 (di solito 05:50-05:58).\n");
    // Tolta la versione, tutto com'era.
    EXPECT_EQ(elementi(comando(si, "togli-corsa-linea", di_linea("CL-000001", "", "", 0, 2)).m, "T-PROVA"), elementi(mandato(), "T-PROVA"));
}

// Chi non ha scritto un minimo si ferma solo se la corsa si accavalla; i minuti li dice lo stesso, anche zero. Sabotaggi: il minimo chiesto a chi non l'ha scritto; il margine zero non detto.
TEST(OrariAttorno, SenzaMinimo) {
    const PacchettoInMemoria m = azienda(mandato(), -1);
    C_E(nuova_ora(m, "05:59").uscita, "alla partenza delle 05:59 da F-STAZIONE 1 minuto, prima 5.");
    C_E(nuova_ora(m, "05:58").uscita, "alla partenza delle 05:58 da F-STAZIONE 0 minuti, prima 5.");
    const std::string e = no_ora(m, "05:55");
    C_E(e, "la corsa (05:55-06:27) si accavalla con l'attivita' VUOTO 05:50-05:58.");
    C_E(e, "  Proposta: PRESA 05:32-05:42 (di solito 05:40-05:50), VUOTO 05:42-05:50 (di solito 05:50-05:58).");   // i minuti di prima: 5
    NON_C_E(e, "margine: accettato");
    EXPECT_EQ(inizio(come_proposto(m, "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 05:55"}), kDopo), "PRESA 05:32-05:42; VUOTO 05:42-05:50; C-CL-000001-V2 05:55-06:27");
    // "margine: accettato" non copre un accavallamento. Sabotaggio.
    C_E(no_ora(m, "05:55", {"margine: accettato"}), "si accavalla con l'attivita' VUOTO 05:50-05:58");
    // Una riga che non serve si dice, non si butta via in silenzio.
    C_E(no_ora(m, "05:59", {"margine: accettato"}), "K-ERR-076: Linee non scritte: riga 2: \"margine: accettato\" non serve");
    C_E(no_ora(m, "05:59", {"turni: come proposto"}), "riga 2: \"turni: come proposto\" non serve");
}

// Meno del minimo ma non meno di prima: era gia' cosi', e non ferma. Sabotaggio: il minimo chiesto anche quando i minuti non sono meno di prima.
TEST(OrariAttorno, QuelloCheEraGiaCosiNonFerma) {
    const PacchettoInMemoria m = azienda(mandato(), 10);   // prima 5 minuti
    EXPECT_EQ(no_ora(m, "06:04"), "");
    EXPECT_EQ(no(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta), "");
    C_E(no_ora(m, "06:02"), "restano 4 minuti, prima 5; il minimo dell'azienda e' 10.\n  Proposta: PRESA 05:34-05:44 (di solito 05:40-05:50), VUOTO 05:44-05:52 (di solito 05:50-05:58).");   // S3: al minimo
    // Il mezzo che gia' prima doveva essere altrove (K-CTR-256) non ferma.
    const PacchettoInMemoria gia = del_turno(mandato(), "correggi-turno", "--turno T-PROVA --versione 1", {"togli: VUOTO 05:50"}).m;
    EXPECT_EQ(no_ora(gia, "06:01"), "");
}

// Dopo la corsa, in avanti: 06:08-06:32 tocca il viaggio delle 06:30 (S15). Si spostano solo le cose toccate. Sabotaggio: il vuoto dopo non si muove.
TEST(OrariAttorno, DopoLaCorsa) {
    const PacchettoInMemoria m = azienda(mandato(), -1);
    const Righe tutta = {"orario: F-STAZIONE 06:08", "orario: F-CASTELROVO-ALTO 06:23", "orario: F-PRADELLO 06:32"};
    const std::string e = no(m, "cambia-corsa-linea", kDaMarzo, tutta);
    C_E(e, "la corsa (06:08-06:32) si accavalla con l'attivita' VUOTO 06:30-06:42.\n  Proposta: VUOTO 06:32-06:44 (di solito 06:30-06:42).");
    C_E(e, "\"turno T-PROVA: orario: VUOTO 06:30 / 06:32-06:44\"");
    EXPECT_EQ(cosa_fa(come_proposto(m, "cambia-corsa-linea", kDaMarzo, tutta), kDopo, "T-PROVA"), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 06:08-06:32; VUOTO 06:32-06:44" + kFine);
    // S2: calano anche i minuti della corsa seguente, e si dicono.
    C_E(comando(m, "cambia-corsa-linea", kDaMarzo, con(tutta, {"turni: come proposto"})).uscita, "alla partenza delle 07:25 da F-STAZIONE 41 minuti, prima 43");
    // Con un minimo di 42 la corsa seguente ne ha meno di quelli, e meno di prima: la proposta non regge.
    C_E(no(azienda(mandato(), 42), "cambia-corsa-linea", kDaMarzo, tutta), "prima della corsa C-CL-000002 (F-STAZIONE, 07:25) restano 41 minuti, prima 43; il minimo dell'azienda e' 42");
}

// 2f: la corsa parte piu' tardi senza toccare niente. Si scrive, si parte alla solita ora, e l'uscita dice quanto si aspetta con le righe per partire dopo, che fanno quello che dicono.
// Sabotaggio: l'attesa piu' lunga non detta.
TEST(OrariAttorno, LaCorsaPartePiuTardi) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const Passo p = nuova_ora(m, "06:15");
    EXPECT_EQ(inizio(p.m, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 06:15-06:27");
    const std::string riga_ = "turno T-PROVA: orario: VUOTO 05:50 / 06:02-06:10";
    C_E(anteprima(m, "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 06:15"}), "ASPETTA 17 MINUTI a F-STAZIONE prima della partenza delle 06:15, prima 5. Per cominciare dopo, nello stesso comando: \"" + riga_ + "\".");
    const PacchettoInMemoria dopo = nuova_ora(m, "06:15", {riga_}).m;
    EXPECT_EQ(inizio(dopo, kDopo), "PRESA 05:52-06:02; VUOTO 06:02-06:10; C-CL-000001-V2 06:15-06:27");
    EXPECT_EQ(inizio(dopo, "2027-02-26"), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001 06:03-06:27");
    // Dopo --scrivi il comando e' kzero correggi-turno (P10), e arriva allo stesso turno.
    const std::string& scritto = p.uscita;
    const std::size_t i = scritto.find("Per cominciare dopo: kzero correggi-turno --turno T-PROVA --versione 1, con ");
    ASSERT_NE(i, std::string::npos) << scritto;
    NON_C_E(scritto, "nello stesso comando");
    Righe righe;
    const std::string riga_intera = scritto.substr(i, scritto.find('\n', i) - i);
    static const std::regex virgolette("\"([^\"]*)\"");
    for (std::sregex_iterator k(riga_intera.begin(), riga_intera.end(), virgolette), fine; k != fine; ++k) righe.push_back((*k)[1]);
    EXPECT_EQ(elementi(del_turno(p.m, "correggi-turno", "--turno T-PROVA --versione 1", righe).m, "T-PROVA"), elementi(dopo, "T-PROVA"));
    // Lo stesso se la corsa arriva prima.
    const Righe presto = {"orario: F-PRADELLO 06:22"};
    C_E(anteprima(m, "cambia-corsa-linea", kDaMarzo, presto), "ASPETTA 8 MINUTI a F-PRADELLO dopo l'arrivo delle 06:22, prima 3. Per ripartire prima, nello stesso comando: \"turno T-PROVA: orario: VUOTO 06:30 / 06:25-06:37\".");
    C_E(cosa_fa(comando(m, "cambia-corsa-linea", kDaMarzo, con(presto, {"turno T-PROVA: orario: VUOTO 06:30 / 06:25-06:37"})).m, kDopo, "T-PROVA"), "C-CL-000001-V2 06:03-06:22; VUOTO 06:25-06:37");
}

// 2a: un'attesa attaccata alla corsa si accorcia e si allunga da sola, se l'azienda l'ha scritto nel tipo di attivita'; se no ci si ferma, e una pausa ferma sempre.
// Sabotaggi: un'attesa che ferma, o che resta lunga; una pausa (o un tipo non scritto) accorciata.
TEST(OrariAttorno, LAttesa) {
    const PacchettoInMemoria m = azienda(con_attesa(), 1);
    ASSERT_EQ(inizio(m, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; ATTESA 05:58-06:03; C-CL-000001 06:03-06:27");
    const PacchettoInMemoria prima = nuova_ora(m, "05:59").m;
    EXPECT_EQ(inizio(prima, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; ATTESA 05:58-05:59; C-CL-000001-V2 05:59-06:27");
    EXPECT_EQ(inizio(prima, "2027-02-26"), inizio(m, "2027-02-26"));
    C_E(nuova_ora(m, "05:59").uscita, "1 minuto, prima 5");   // attesa compresa
    EXPECT_EQ(inizio(nuova_ora(m, "06:08").m, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; ATTESA 05:58-06:08; C-CL-000001-V2 06:08-06:27");
    // Non resta niente: quei giorni non c'e'. Con la proposta torna, tra il viaggio e la corsa.
    EXPECT_EQ(inizio(nuova_ora(azienda(con_attesa(), -1), "05:58").m, kDopo), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 05:58-06:27");
    EXPECT_EQ(inizio(come_proposto(azienda(con_attesa(), -1), "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 05:55"}), kDopo),
              "PRESA 05:32-05:42; VUOTO 05:42-05:50; ATTESA 05:50-05:55; C-CL-000001-V2 05:55-06:27");
    // Chi non lo scrive si ferma, e l'attesa si sposta come tutto il resto, con la sua durata.
    const PacchettoInMemoria rigida = azienda(con_attesa(), -1, {});
    C_E(no_ora(rigida, "05:59"), "si accavalla con l'attivita' ATTESA 05:58-06:03.\n  Proposta: PRESA 05:36-05:46 (di solito 05:40-05:50), VUOTO 05:46-05:54 (di solito 05:50-05:58), ATTESA 05:54-05:59 (di solito 05:58-06:03).");
    for (const char* tipo : {"PAUSA", "RICARICA"}) C_E(no_ora(azienda(con_attesa("05:58-06:03", tipo), -1), "05:59"), std::string("si accavalla con l'attivita' ") + tipo + " 05:58-06:03");
    // Un'attesa dopo la corsa.
    const PacchettoInMemoria dopo = azienda(con_attesa("06:27-06:30"), -1);
    EXPECT_EQ(cosa_fa(comando(dopo, "cambia-corsa-linea", kDaMarzo, {"orario: F-PRADELLO 06:29"}).m, kDopo, "T-PROVA"),
              "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 06:03-06:29; ATTESA 06:29-06:30" + kVuoto + kFine);
    EXPECT_EQ(cosa_fa(comando(dopo, "cambia-corsa-linea", kDaMarzo, {"orario: F-PRADELLO 06:25"}).m, kDopo, "T-PROVA"),
              "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001-V2 06:03-06:25; ATTESA 06:25-06:30" + kVuoto + kFine);
    // Tolta la versione, tutto torna.
    EXPECT_EQ(elementi(comando(prima, "togli-corsa-linea", di_linea("CL-000001", "", "", 0, 2)).m, "T-PROVA"), elementi(m, "T-PROVA"));
}

// 2d: quando non c'e' una proposta, il perche'. Sabotaggi: una riserva spostata; una pausa accorciata; un altro turno toccato.
TEST(OrariAttorno, NienteProposta) {
    const auto con_ = [](const Righe& r, int minimo = -1) { return azienda(del_turno(mandato(), "correggi-turno", "--turno T-PROVA --versione 1", r).m, minimo); };
    const std::string togli = "togli: PRESA 05:40";
    C_E(no_ora(con_({togli, "aggiungi attivita: RISERVA / L-RIMESSA-ALFA / 05:00-05:50"}), "05:55"), "Nessuna proposta: andrebbe spostata la RISERVA 05:00-05:50.");
    C_E(no_ora(con_({togli, "aggiungi attivita: REPERIBILE / L-RIMESSA-ALFA / 05:00-05:50"}), "05:55"), "Nessuna proposta: andrebbe spostata la REPERIBILE 05:00-05:50.");
    // Una pausa si sposta intera; se cosi' finirebbe su un'altra corsa si accorcerebbe, e non si propone.
    const PacchettoInMemoria pausa = con_({"togli: PRESA 05:40", "togli: VUOTO 05:50", "togli: VUOTO 06:30", "aggiungi attivita: PAUSA / F-PRADELLO / 06:27-07:00", "aggiungi attivita: VUOTO / F-PRADELLO / verso F-STAZIONE / 07:00-07:12 / km vuoti 13,5"});
    const auto due = [&](const char* ora) { return no(pausa, "cambia-corsa-linea", di_linea("CL-000002", "2027-03-01"), {std::string("orario: F-STAZIONE ") + ora}); };
    C_E(due("07:10"), "Nessuna proposta: la PAUSA 06:27-07:00 si accorcerebbe.");
    // Prima c'e' un'altra corsa: i minuti si possono solo accettare.
    const PacchettoInMemoria attaccate = con_({"togli: VUOTO 06:30"}, 60);
    const std::string e = no(attaccate, "cambia-corsa-linea", di_linea("CL-000002", "2027-03-01"), {"orario: F-STAZIONE 07:20"});
    C_E(e, "restano 53 minuti, prima 58; il minimo dell'azienda e' 60.\n  Nessuna proposta: prima c'e' un'altra corsa (C-CL-000001 06:03-06:27): i minuti si possono solo accettare.\n  Per lasciare le ore di prima: \"margine: accettato\".");
    C_E(no(con_({"togli: VUOTO 06:30"}), "cambia-corsa-linea", di_linea("CL-000002", "2027-03-01"), {"orario: F-STAZIONE 06:25"}), "Nessuna proposta: andrebbe spostata un'altra corsa (C-CL-000001 06:03-06:27).");
    // Una corsa sopra un'altra: detto una volta sola.
    const std::string sopra = no(con_({"togli: VUOTO 06:30"}), "cambia-corsa-linea", di_linea("CL-000002", "2027-03-01"), {"orario: F-STAZIONE 06:25"});
    EXPECT_EQ(sopra.find("Turno T-PROVA"), sopra.rfind("Turno T-PROVA")) << sopra;
    // Il turno comincerebbe il giorno prima.
    C_E(no_ora(azienda(mandato(), -1), "00:10"), "Nessuna proposta: il turno comincerebbe il giorno prima.");
    C_E(no_ora(con_({togli}), "00:10"), "Nessuna proposta: il turno comincerebbe il giorno prima.");   // anche se prima c'e' solo il viaggio
    // La proposta toccherebbe un altro turno della stessa persona.
    const PacchettoInMemoria altro = azienda(del_turno(mandato(), "nuovo-turno", "--turno T-ALBA --azienda ALFA --ruolo autista --dal 2026-09-14 --al 2027-06-10",
                                                       {"calendario: CAL-LV-FER", "mezzo: ALFA-10", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PULIZIA / L-RIMESSA-ALFA / 04:30-05:35"}).m, -1);
    PacchettoInMemoria stessa = altro;
    cambia(stessa, "servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", "SF-ALBA"}, {"turno", "T-ALBA"}, {"persona", "P-X"}, {"calendario", "CAL-FERIALI"}}); });
    const std::string t = no_ora(stessa, "05:55");
    C_E(t, "Nessuna proposta: anche spostando quello che c'e' attorno non torna: K-CTR-063");
    EXPECT_EQ(no_ora(stessa, "05:55", {"turno T-PROVA: non la fa"}), "");
    C_E(no_ora(altro, "05:55"), "Proposta: PRESA 05:32-05:42");
}

// 2a e 2d: la prima fermata e' un'altra. Ci si ferma, la durata non si inventa, e la riga da completare c'e'. Sabotaggi: scritta con il solo avviso; una durata inventata.
TEST(OrariAttorno, UnAltroLuogo) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const Righe da_lagobello = {"togli fermata: F-STAZIONE", "aggiungi fermata prima F-CASTELROVO-ALTO: 06:05 / F-LAGOBELLO"};
    const std::string e = no(m, "cambia-corsa-linea", kDaMarzo, da_lagobello);
    C_E(e, "il mezzo e' a F-STAZIONE, e la corsa comincia a F-LAGOBELLO.\n  Nessuna proposta: il luogo non e' quello di prima, e quanto ci vuole per arrivarci non si inventa.\n"
           "  Da completare con le ore e i km veri: \"turno T-PROVA: sostituisci VUOTO 05:50: attivita: VUOTO / L-RIMESSA-ALFA / verso F-LAGOBELLO / HH:MM-HH:MM / km vuoti KM / serve a C-CL-000001-V2\".");
    NON_C_E(e, "margine: accettato");
    const std::string scritta = "turno T-PROVA: sostituisci VUOTO 05:50: attivita: VUOTO / L-RIMESSA-ALFA / verso F-LAGOBELLO / 05:48-06:01 / km vuoti 7 / serve a C-CL-000001-V2";
    const Passo p = comando(m, "cambia-corsa-linea", kDaMarzo, con(da_lagobello, {scritta}));
    EXPECT_EQ(inizio(p.m, kDopo), "PRESA 05:38-05:48; VUOTO 05:48-06:01; C-CL-000001-V2 06:05-06:27");   // la presa segue il viaggio (2c)
    EXPECT_EQ(inizio(p.m, "2027-02-26"), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001 06:03-06:27");
    senza_errori(p.m, "un altro luogo");
    EXPECT_EQ(controlla(p.m).quanti("K-CTR-256"), controlla(mandato()).quanti("K-CTR-256"));
    // L'ultima fermata.
    C_E(no(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "togli fermata: F-PRADELLO"}), "la corsa finisce a F-CASTELROVO-ALTO, e poi il mezzo parte da F-PRADELLO.");
    // Un assistente non porta il mezzo (S8): non si ferma per il luogo.
    EXPECT_EQ(no(m, "cambia-corsa-linea", kDaMarzo, con(da_lagobello, {"turno T-PROVA: non la fa"})), "");
}

// La corsa si sposta di tanto: finisce sopra il suo viaggio, o oltre un'altra corsa.
TEST(OrariAttorno, UnCambioGrande) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const Righe alle_cinque = {"orario: F-STAZIONE 05:40", "orario: F-CASTELROVO-ALTO 05:55", "orario: F-PRADELLO 06:04"};
    const std::string e = no(m, "cambia-corsa-linea", kDaMarzo, alle_cinque);
    C_E(e, "la corsa (05:40-06:04) si accavalla con l'attivita' PRESA 05:40-05:50; la corsa (05:40-06:04) si accavalla con l'attivita' VUOTO 05:50-05:58.\n  Proposta: PRESA 05:19-05:29 (di solito 05:40-05:50), VUOTO "
           "05:29-05:37 (di solito 05:50-05:58).");
    EXPECT_EQ(cosa_fa(come_proposto(m, "cambia-corsa-linea", kDaMarzo, alle_cinque), kDopo, "T-PROVA"), "PRESA 05:19-05:29; VUOTO 05:29-05:37; C-CL-000001-V2 05:40-06:04" + kVuoto + kFine);
    // Dopo l'altra corsa il mezzo e' in rimessa: nessuna proposta.
    C_E(no(m, "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 09:00", "orario: F-CASTELROVO-ALTO 09:15", "orario: F-PRADELLO 09:24"}),
        "il mezzo e' a L-RIMESSA-ALFA, e la corsa comincia a F-STAZIONE.\n  Nessuna proposta: il luogo non e' quello di prima");
}

// 2e: le righe scritte a mano, e che cosa si puo' scrivere. Valgono solo nei giorni della corsa nuova; una riga vince su "come proposto".
TEST(OrariAttorno, LeRigheAMano) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    EXPECT_EQ(inizio(nuova_ora(m, "05:59", {"turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53"}).m, kDopo), "PRESA 05:35-05:45; VUOTO 05:45-05:53; C-CL-000001-V2 05:59-06:27");
    EXPECT_EQ(inizio(nuova_ora(m, "05:59", {"turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53", "turno T-PROVA: orario: PRESA 05:40 / 05:30-05:40"}).m, kDopo),
              "PRESA 05:30-05:40; VUOTO 05:45-05:53; C-CL-000001-V2 05:59-06:27");
    const PacchettoInMemoria due = comando(azienda(mandato(), 3), "cambia-corsa-linea", di_linea("CL-000004", "2027-03-01"), {"orario: F-STAZIONE 09:58"}).m;
    EXPECT_EQ(cosa_fa(due, kDopo, "T-UNO"), "C-CL-000004-V2 09:58-10:20");
    // Una riga vince su "come proposto", che vale per gli altri turni.
    C_E(no_ora(m, "05:59", {"turni: come proposto", "turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53"}), "\"turni: come proposto\" non serve");
    // Le ore scritte non bastano: si dice, e senza righe il comando propone.
    C_E(no_ora(m, "05:59", {"turno T-PROVA: orario: VUOTO 05:50 / 05:49-05:57"}), "restano 2 minuti, prima 5; il minimo dell'azienda e' 3.\n  Nessuna proposta: gli orari di questo turno sono scritti a mano in queste righe, e non bastano; senza, il comando ne propone.");
    // Togliere e aggiungere.
    const PacchettoInMemoria senza = nuova_ora(m, "05:59", {"turno T-PROVA: togli: PRESA 05:40", "turno T-PROVA: orario: VUOTO 05:50 / 05:47-05:55", "turno T-PROVA: aggiungi attivita: PRESA / L-RIMESSA-ALFA / 05:42-05:47"}).m;
    EXPECT_EQ(inizio(senza, kDopo), "PRESA 05:42-05:47; VUOTO 05:47-05:55; C-CL-000001-V2 05:59-06:27");
    EXPECT_EQ(inizio(senza, "2027-02-26"), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001 06:03-06:27");
    // "non la fa", con in piu' l'attivita' che in quei giorni non serve (D5).
    const PacchettoInMemoria via = nuova_ora(m, "05:59", {"turno T-PROVA: non la fa", "turno T-PROVA: togli: PRESA 05:40", "turno T-PROVA: togli: VUOTO 06:30"}).m;
    EXPECT_EQ(cosa_fa(via, kDopo, "T-PROVA"), "C-CL-000002 07:25-07:49; VUOTO 07:52-08:04");
    EXPECT_EQ(cosa_fa(via, "2027-02-26", "T-PROVA"), cosa_fa(mandato(), "2027-02-26", "T-PROVA"));
    // Scritte male.
    const auto e = [&](const char* r) { return no_ora(m, "05:59", {r}); };
    C_E(e("turno T-PROVA: orario: VUOTO 05:50"), "K-ERR-050");
    C_E(e("turno T-PROVA: togli: C-CL-000002"), "nel turno non c'e' C-CL-000002 (riga 2). Ci sono: ");
    C_E(e("turno T-PROVA: aggiungi corsa: C-CL-000002"), "qui si scrivono solo le attivita'");
    C_E(e("turno T-PROVA: orario: VUOTO / 05:45-05:53"), "indica piu' di un elemento (riga 2)");
    C_E(e("turno T-PROVA: aggiungi attivita: NIENTE / L-RIMESSA-ALFA / 05:42-05:47"), "non ha l'attivita' NIENTE");
    C_E(e("turno T-SOLO: togli: PRESA 05:40"), "riga 2: il turno T-SOLO in quei giorni non segue questa corsa");
    C_E(e("turni: come propone lui"), "si scrive \"turni: come proposto\"");
    C_E(e("margine: 3"), "si scrive \"margine: accettato\"");
}

// Le condizioni: due deviazioni sullo stesso viaggio, e tolta una l'altra resta giusta (o il comando si ferma e propone). Sabotaggi: due viaggi, o nessuno; tolta una, l'altra sbagliata.
TEST(OrariAttorno, DueDeviazioniSulloStessoViaggio) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const auto viaggi = [&](const PacchettoInMemoria& x, const char* data) {
        std::string t;
        for (const JsonDati& e : nella_giornata_di(x, data, "T-PROVA"))
            if (e.value("attivita", "") == "VUOTO" && e.at("luogo").at("codice") == "F-PRADELLO" && e.at("verso").at("codice") == "F-STAZIONE") t += e.at("inizio").get<std::string>() + " ";
        return t;
    };
    // La prima finisce alle 06:34, e il viaggio comincia alle 06:34. Nella seconda la corsa parte alle 07:40, e chi scrive fa partire il viaggio dopo.
    const Cambia prima = di_linea("CL-000001", "2027-02-10", "2027-02-19"), seconda = di_linea("CL-000002", "2027-02-15", "2027-02-26");
    const Righe tardi = {"motivo: Lavori", "orario: F-PRADELLO 06:34", "turni: come proposto"}, dopo = {"motivo: Fiera", "orario: F-STAZIONE 07:40", "turno T-PROVA: orario: VUOTO 06:30 / 06:45-06:57"};
    const auto uno = [&](const PacchettoInMemoria& x, const std::map<const char*, const char*>& attesi, const char* dove) {
        for (const auto& [quando, ora] : attesi) EXPECT_EQ(viaggi(x, quando), ora) << dove << ", " << quando;
        senza_errori(x, dove);
    };
    PacchettoInMemoria a = comando(comando(m, "nuova-deviazione", seconda, dopo).m, "nuova-deviazione", prima, tardi).m;
    uno(a, {{"2027-02-09", "06:30 "}, {"2027-02-10", "06:34 "}, {"2027-02-16", "06:45 "}, {"2027-02-22", "06:45 "}, {"2027-03-01", "06:30 "}}, "tutte e due");
    uno(comando(a, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m, {{"2027-02-10", "06:30 "}, {"2027-02-16", "06:45 "}, {"2027-02-22", "06:45 "}}, "tolta la prima");
    uno(comando(a, "togli-deviazione", di_linea("CL-000002", "", "", 1)).m, {{"2027-02-10", "06:34 "}, {"2027-02-16", "06:34 "}, {"2027-02-22", "06:30 "}}, "tolta la seconda");
    a = comando(comando(m, "nuova-deviazione", prima, tardi).m, "nuova-deviazione", seconda, dopo).m;
    uno(a, {{"2027-02-10", "06:34 "}, {"2027-02-16", "06:34 "}, {"2027-02-22", "06:45 "}}, "nell'altro ordine");
    uno(comando(a, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m, {{"2027-02-10", "06:30 "}, {"2027-02-16", "06:45 "}, {"2027-02-22", "06:45 "}}, "nell'altro ordine, tolta la prima");
    // La seconda sta tutta dentro la prima, con il suo viaggio scritto a mano (4 minuti). Tolta la prima torna il viaggio solito, che arriva troppo tardi: ci si ferma, con la proposta.
    const PacchettoInMemoria b = comando(comando(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-26"), tardi).m, "nuova-deviazione", di_linea("CL-000002", "2027-02-15", "2027-02-19"),
                                         {"motivo: Fiera", "orario: F-STAZIONE 06:43", "turno T-PROVA: orario: VUOTO 06:34 / 06:34-06:38"}).m;
    uno(b, {{"2027-02-10", "06:34 "}, {"2027-02-16", "06:34 "}}, "una dentro l'altra");
    const Cambia via = di_linea("CL-000001", "", "", 1);
    const std::string e = no(b, "togli-deviazione", via);
    C_E(e, "prima della corsa C-CL-000002-D1 (F-STAZIONE, 06:43) resta 1 minuto, prima 5; il minimo dell'azienda e' 3.\n  Proposta: VUOTO 06:28-06:40 (di solito 06:30-06:42).");
    C_E(e, "Ripetere il comando con --righe e, sull'ingresso, la riga scelta");
    const PacchettoInMemoria c = comando(b, "togli-deviazione", via, {"turni: come proposto"}).m;
    uno(c, {{"2027-02-10", "06:30 "}, {"2027-02-16", "06:28 "}, {"2027-02-22", "06:30 "}}, "con la proposta");
    EXPECT_EQ(elementi(comando(c, "togli-deviazione", di_linea("CL-000002", "", "", 1)).m, "T-PROVA"), elementi(mandato(), "T-PROVA"));
}

// Annullata la corsa spostata: il viaggio che serve a lei e' annullato, la presa no, e resta alle ore di quei giorni. Una cosa annullata non ferma (K-CTR-259 lo dice lo stesso).
// Sabotaggi: la presa annullata con la corsa; il viaggio con la condizione mai annullato; ci si ferma per una corsa annullata.
TEST(OrariAttorno, LeCoseAnnullate) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const Cambia dieci = di_linea("CL-000001", "2027-02-10", "2027-02-19");
    const PacchettoInMemoria d = comando(m, "nuova-deviazione", dieci, {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    EXPECT_EQ(inizio(ferma_corse(d, "CL-000001", "2027-02-11", "2027-02-11").m, "2027-02-11"), "PRESA 05:38-05:48; VUOTO 05:48-05:56 annullata; C-CL-000001-D1 05:59-06:27 annullata");
    PacchettoInMemoria senza_due = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"sostituisci VUOTO 06:30: attivita: VUOTO / F-PRADELLO / verso F-STAZIONE / 06:30-06:42 / km vuoti 13,5 / serve a C-CL-000002"}).m;
    senza_due = ferma_corse(senza_due, "CL-000002", "2027-02-10", "2027-02-10").m;
    const Righe lunga = {"motivo: Lavori", "orario: F-PRADELLO 07:30"};
    const Passo p = comando(senza_due, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-10"), lunga);
    EXPECT_GT(controlla(p.m).quanti("K-CTR-259"), controlla(senza_due).quanti("K-CTR-259"));
    C_E(no(senza_due, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-11"), lunga), "Turno T-PROVA, il 2027-02-11");
}

// Il mezzo che passa da un turno all'altro: l'ultima fermata e' un'altra, e il turno dopo lo aspetta dove la corsa non arriva piu'. Lo dice K-CTR-256, e il comando si ferma.
TEST(OrariAttorno, IlMezzoPassaAUnAltroTurno) {
    PacchettoInMemoria m = del_turno(mandato(), "correggi-turno", "--turno T-SOLO --versione 1", {"fine: L-RIMESSA-ALFA"}).m;
    JsonDati turni = documento(m, "turni.json");
    const std::string mezzo = versione(per_codice_json(turni["turni"], "T-SOLO"), 1).at("mezzo").at("codice").get<std::string>();
    m = del_turno(m, "nuovo-turno", "--turno T-DOPO --azienda ALFA --ruolo autista --dal 2026-09-14 --al 2027-06-10",
                  {"calendario: CAL-LV-FER", "mezzo: " + mezzo, "inizio: F-PRADELLO", "fine: L-RIMESSA-ALFA", "attivita: VUOTO / F-PRADELLO / verso L-RIMESSA-ALFA / 09:40-09:52 / km vuoti 6,4"}).m;
    const Righe corta = {"motivo: Lavori", "togli fermata: F-PRADELLO", "aggiungi fermata dopo F-STAZIONE: 09:20 / F-CASTELROVO-ALTO"};
    const Cambia quella = di_linea("CL-000003", "2027-02-10", "2027-02-12");
    const std::string e = no(m, "nuova-deviazione", quella, corta);
    C_E(e, "K-ERR-083: Linee e turni non scritti: il mezzo era al posto giusto e adesso no. K-CTR-256: ");
    C_E(e, "nello stesso comando scrivere il viaggio che ci va, con le ore e i km veri (\"turno T-DOPO: aggiungi attivita: TIPO / F-CASTELROVO-ALTO / verso F-PRADELLO / HH:MM-HH:MM / km vuoti KM\")");
    C_E(e, "oppure se il turno T-SOLO non puo' farla");
    NON_C_E(e, "comincia o finisce da un'altra parte");   // non e' il capo di un turno: il mezzo passa da uno all'altro
    EXPECT_EQ(no(m, "nuova-deviazione", quella, con(corta, {"turno T-SOLO: aggiungi attivita: VUOTO / F-CASTELROVO-ALTO / verso F-PRADELLO / 09:25-09:35 / km vuoti 5"})), "");
}

// S1: i minuti si contano fino alla partenza, l'accavallamento guarda l'arrivo.
TEST(OrariAttorno, LaPartenzaDopoLArrivo) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const auto fermate = [](const char* arriva) { return Righe{std::string("fermata: ") + arriva + " / F-STAZIONE / parte 06:03", "fermata: 06:18 / F-CASTELROVO-ALTO / km 8,4", "fermata: 06:27 / F-PRADELLO / km 5,1"}; };
    C_E(comando(m, "cambia-corsa-linea", kDaMarzo, fermate("05:59")).uscita, "alla partenza delle 06:03 da F-STAZIONE 5 minuti, come prima.");
    C_E(no(m, "cambia-corsa-linea", kDaMarzo, fermate("05:57")), "la corsa (05:57-06:27) si accavalla con l'attivita' VUOTO 05:50-05:58.\n  Proposta: PRESA 05:39-05:49 (di solito 05:40-05:50), VUOTO 05:49-05:57");
}

// S9: la stessa attivita' con ore diverse in giorni diversi. Nessuna proposta, con il perche' e la strada.
TEST(OrariAttorno, OreDiverseInGiorniDiversi) {
    // Il martedi' il viaggio dura un minuto di meno: la presa, attaccata, dovrebbe spostarsi in due modi.
    const PacchettoInMemoria m = azienda(del_turno(mandato(), "correggi-turno", "--turno T-PROVA --versione 1",
                                                   {"togli: VUOTO 05:50", "aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / giorni lunedi, mercoledi, giovedi, venerdi / km vuoti 1",
                                                    "aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:51-05:58 / giorni martedi / km vuoti 1"}).m, 3);
    const std::string e = no_ora(m, "05:59");
    C_E(e, "Nessuna proposta: PRESA 05:40-05:50 dovrebbe avere ore diverse in giorni diversi (05:38-05:48, 05:39-05:49): servono due versioni del turno");
    EXPECT_EQ(inizio(nuova_ora(m, "05:59", {"turno T-PROVA: orario: PRESA 05:40 / 05:30-05:40", "turno T-PROVA: orario: VUOTO 05:50 / 05:48-05:56", "turno T-PROVA: orario: VUOTO 05:51 / 05:49-05:56"}).m, kDopo),
              "PRESA 05:30-05:40; VUOTO 05:49-05:56; C-CL-000001-V2 05:59-06:27");
}

// C2: con "non la fa" l'uscita dice quello che resta davvero, letto dal turno finito. Sabotaggio: letto prima delle righe delle attivita'.
TEST(OrariAttorno, QuelloCheRestaSiLeggeDalTurnoFinito) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const Cambia dieci = di_linea("CL-000001", "2027-02-10", "2027-02-19");
    const Righe base = {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turno T-PROVA: non la fa"};
    const auto resta = [&](const Righe& r) {
        const Cambia json = [&](auto& p) { dieci(p); p.formato = kzero::api::Formato::Json; };
        const JsonDati uscita = JsonDati::parse(comando(m, "nuova-deviazione", json, con(base, r)).uscita);
        for (const JsonDati& v : uscita.at("turni_che_seguono"))
            if (v.at("turno") == "T-PROVA") return v.at("restano").get<Righe>();
        return Righe{"manca la voce"};
    };
    const std::string presa = "l'attivita' PRESA delle 05:40", fine = "l'attivita' VUOTO delle 07:52";
    EXPECT_EQ(resta({}), (Righe{presa, "l'attivita' VUOTO delle 06:30", fine}));
    EXPECT_EQ(resta({"turno T-PROVA: togli: VUOTO 06:30"}), (Righe{presa, fine}));
    EXPECT_EQ(resta({"turno T-PROVA: orario: VUOTO 06:30 / 06:31-06:43"}), (Righe{presa, "l'attivita' VUOTO delle 06:31", fine}));
    C_E(comando(m, "nuova-deviazione", dieci, con(base, {"turno T-PROVA: togli: VUOTO 06:30"})).uscita, "In quei giorni si fanno lo stesso: " + presa + ", " + fine + ".\n");
    // Non resta niente: la frase non c'e'.
    const Righe tutte = {"turno T-PROVA: togli: VUOTO 06:30", "turno T-PROVA: togli: PRESA 05:40", "turno T-PROVA: togli: VUOTO 07:52"};
    EXPECT_EQ(resta(tutte), Righe{});
    NON_C_E(comando(m, "nuova-deviazione", dieci, con(base, tutte)).uscita, "si fanno lo stesso");
}

// M1: corretta la corsa di sempre non e' "solo in quei giorni", e "di solito" non e' piu' vero. Corretta una deviazione i giorni sono i suoi.
TEST(OrariAttorno, LUscitaDiUnaCorrezione) {
    const PacchettoInMemoria m = azienda(mandato(), 3);
    const std::string t = comando(m, "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 1), {"orario: F-STAZIONE 05:59", "turni: come proposto"}, "2027-01-20").uscita;
    C_E(t, "      Nel turno: PRESA 05:38-05:48 (prima 05:40-05:50), VUOTO 05:48-05:56 (prima 05:50-05:58).\n");
    for (const char* x : {"Solo in quei giorni", "di solito"}) NON_C_E(t, x);
    const PacchettoInMemoria d = comando(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    C_E(comando(d, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"orario: F-STAZIONE 05:57", "turni: come proposto"}).uscita,
        "      Solo in quei giorni: PRESA 05:36-05:46 (prima 05:38-05:48), VUOTO 05:46-05:54 (prima 05:48-05:56).\n");
    // Tolta la deviazione tornano le ore di sempre: quelle di prima non erano "di solito".
    C_E(comando(d, "togli-deviazione", di_linea("CL-000001", "", "", 1)).uscita, "      In quei giorni: PRESA 05:40-05:50 (prima 05:38-05:48), VUOTO 05:50-05:58 (prima 05:48-05:56).\n");
}

// T1: una riga a mano su un'attivita' che vale anche in altri giorni con la stessa corsa. Rifiutata, comunque torni la corsa: la presa degli altri giorni non si sposta da sola.
// Sabotaggio: altri_giorni() sempre vuota (la presa andrebbe alle 05:35 in tutti gli altri giorni).
TEST(OrariAttorno, UnaRigaNonCambiaGliAltriGiorni) {
    const PacchettoInMemoria m = comando(azienda(mandato(), 3), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    const Cambia con_righe = [](auto& p) {
        di_linea("CL-000001", "", "", 1)(p);
        p.righe_dei_turni = true;
    };
    for (const char* riga : {"turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53", "turno T-PROVA: togli: VUOTO 06:30", "turno T-PROVA: aggiungi attivita: PULIZIA / F-PRADELLO / 06:44-06:50"}) {
        const std::string e = no(m, "togli-deviazione", con_righe, {riga});
        C_E(e, "K-ERR-076: Linee non scritte: riga 1: in altri ");
        C_E(e, " giorni il turno T-PROVA fa la stessa corsa C-CL-000001, e la riga cambierebbe anche quelli");
        C_E(e, "Niente e' cambiato.");
    }
    // Una deviazione accorciata: nei giorni ridati alla corsa di sempre e' lo stesso.
    C_E(no(m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-15", "turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53"}), "e la riga cambierebbe anche quelli");
    // Le ore della deviazione invece sono solo sue.
    senza_errori(comando(m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"nota: Lavori lunghi", "orario: F-STAZIONE 05:58", "turno T-PROVA: orario: VUOTO 05:48 / 05:45-05:53"}).m, "la deviazione");
}

// T2: la corsa e' stata ferma (finita il 30/4, riprende il 17/5). "Prima" e' l'ultimo giorno in cui il turno l'ha fatta. Sabotaggio: com_era() non torna indietro nei giorni.
TEST(OrariAttorno, PrimaDiUnPeriodoFermo) {
    const auto ferma = [](const PacchettoInMemoria& m) { return comando(m, "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 1), {"al: 2027-04-30"}).m; };
    const Cambia maggio = di_linea("CL-000001", "2027-05-17");
    const Righe righe = {"al: 2027-06-10", "orario: F-STAZIONE 05:59"};
    C_E(comando(ferma(azienda(mandato(), -1)), "cambia-corsa-linea", maggio, righe).uscita, "alla partenza delle 05:59 da F-STAZIONE 1 minuto, prima 5");
    const PacchettoInMemoria m = ferma(azienda(mandato(), 3));
    const std::string e = no(m, "cambia-corsa-linea", maggio, righe), riga = "turno T-PROVA: orario: VUOTO 05:50 / 05:48-05:56";
    C_E(e, "K-ERR-083");
    C_E(e, "resta 1 minuto, prima 5; il minimo dell'azienda e' 3");
    C_E(e, "\"" + riga + "\"");
    const PacchettoInMemoria dopo = comando(m, "cambia-corsa-linea", maggio, con(righe, {riga})).m;
    senza_errori(dopo, riga);
    EXPECT_TRUE(contiene(cosa_fa(dopo, "2027-05-17", "T-PROVA"), "PRESA 05:38-05:48; VUOTO 05:48-05:56; ")) << cosa_fa(dopo, "2027-05-17", "T-PROVA");
}

// L'uscita JSON.
TEST(OrariAttorno, Json) {
    const auto j = [&](const PacchettoInMemoria& m, const Righe& r) {
        return JsonDati::parse(comando(m, "cambia-corsa-linea", [](auto& p) { kDaMarzo(p); p.formato = kzero::api::Formato::Json; }, r).uscita).at("turni_che_seguono")[0].at("orari");
    };
    EXPECT_EQ(j(azienda(mandato(), 3), {"orario: F-STAZIONE 05:59", "turni: come proposto"}), JsonDati::parse(R"([{"giornate":{"quante":72,"periodi":[{"dal":"2027-03-01","al":"2027-06-10"}]},
        "di_solito":{"dalle":"05:40","alle":"08:04"},"adesso":{"dalle":"05:38","alle":"08:04"},
        "partenze":[{"corsa":"C-CL-000001-V2","luogo":"F-STAZIONE","ora":"05:59","minuti_prima":5,"minuti":3}],"attese":[],
        "spostate":[{"attivita":"PRESA","luogo":"L-RIMESSA-ALFA","di_solito":{"dalle":"05:40","alle":"05:50"},"adesso":{"dalle":"05:38","alle":"05:48"}},
                    {"attivita":"VUOTO","luogo":"L-RIMESSA-ALFA","di_solito":{"dalle":"05:50","alle":"05:58"},"adesso":{"dalle":"05:48","alle":"05:56"}}]}])"));
    const Cambia json = [](auto& p) { kDaMarzo(p); p.formato = kzero::api::Formato::Json; };
    EXPECT_EQ(JsonDati::parse(anteprima(mandato(), "cambia-corsa-linea", json, {"orario: F-STAZIONE 06:15"})).at("turni_che_seguono")[0].at("orari")[0].at("attese"),
              JsonDati::parse(R"([{"quando":"prima","luogo":"F-STAZIONE","ora":"06:15","minuti_prima":5,"minuti":17,"riga":"turno T-PROVA: orario: VUOTO 05:50 / 06:02-06:10","righe_correggi_turno":[]}])"));
}
