// K-Zero - la strada di ogni rifiuto dei turni che seguono le linee, eseguita come e' scritta (K-049, correzioni C1). Dati inventati (seguono_prove.hpp).
#include "seguono_prove.hpp"
#include "strade_turni.hpp"
#include "turno_giorni.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const Cambia kQuattro = di_linea("CL-000004", "2027-02-10", "2027-02-19");
const Righe kSenzaFermata = {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO"}, kTuttaUno = {"turno T-UNO: pezzo: intera", "turno T-DUE: non la fa"}, kTuttaDue = {"turno T-DUE: pezzo: intera", "turno T-UNO: non la fa"},
            kSpostata = {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO", "aggiungi fermata dopo F-STAZIONE: 10:18 / F-CASTELROVO"},
            kPezzi = {"turno T-UNO: pezzo: da F-STAZIONE / a F-CASTELROVO", "turno T-DUE: pezzo: da F-CASTELROVO / a F-PRADELLO"};

// T-UNO e T-DUE si dividono la corsa delle 10 a Castelrovo alto; con un mezzo solo cambia solo chi guida.
const PacchettoInMemoria& un_mezzo() {
    static const PacchettoInMemoria m = del_turno(mandato(), "correggi-turno", "--turno T-DUE --versione 1", {"mezzo: ALFA-10"}).m;
    return m;
}
int salti(const PacchettoInMemoria& m) { return controlla(m).quanti("K-CTR-256"); }
// Il rifiuto, la sua strada, e lo stesso comando: si scrive. Tolta la deviazione non resta nessun avviso in piu'.
PacchettoInMemoria fino_in_fondo(const PacchettoInMemoria& m, const std::string& nome, const Cambia& f, const Righe& righe, const std::string& strada) {
    const std::string e = no(m, nome, f, righe);
    C_E(e, "K-ERR-083: Linee e turni non scritti: il mezzo era al posto giusto e adesso no.");
    C_E(e, "se il mezzo ci va davvero, nello stesso comando scrivere il viaggio");
    C_E(e, "se in quei giorni il turno comincia o finisce da un'altra parte, prima scriverlo nel turno (" + strada + "), poi ripetere questo comando com'e'");
    const PacchettoInMemoria pronto = segui_la_strada(m, e), dopo = comando(pronto, nome, f, righe).m;
    senza_errori(dopo, strada);
    EXPECT_EQ(salti(dopo), salti(m)) << strada;
    return dopo;
}

}  // namespace

// C1 a: la corsa la fa uno solo, e quei giorni il suo turno finisce (o comincia) da un'altra parte. Sabotaggi: il capo sbagliato (inizio per fine); il luogo di prima al posto di quello nuovo.
TEST(Strade, IlCapoDelTurno) {
    const std::string date = " --dal 2027-02-10 --al 2027-02-19, con ";
    const PacchettoInMemoria uno = fino_in_fondo(un_mezzo(), "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaUno), "kzero cambia-turno --turno T-UNO" + date + "\"fine: F-PRADELLO\"");
    EXPECT_EQ(cosa_fa(uno, "2027-02-10", "T-UNO"), "C-CL-000004-D1 10:00-10:27");
    EXPECT_EQ(cosa_fa(uno, "2027-02-22", "T-UNO"), "C-CL-000004 10:00-10:20");
    EXPECT_EQ(salti(comando(uno, "togli-deviazione", di_linea("CL-000004", "", "", 1)).m), salti(un_mezzo()));
    const PacchettoInMemoria due = fino_in_fondo(un_mezzo(), "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaDue), "kzero cambia-turno --turno T-DUE" + date + "\"inizio: F-STAZIONE\"");
    EXPECT_EQ(cosa_fa(due, "2027-02-10", "T-DUE"), "C-CL-000004-D1 10:00-10:27");
    // Due mezzi e il punto di cambio spostato: un comando per turno.
    const PacchettoInMemoria spostata = fino_in_fondo(mandato(), "nuova-deviazione", kQuattro, con(kSpostata, kPezzi),
                  "kzero cambia-turno --turno T-DUE" + date + "\"inizio: F-CASTELROVO\"; e kzero cambia-turno --turno T-UNO" + date + "\"fine: F-CASTELROVO\"");
    // Tolta la deviazione i due capi non vanno piu' bene: ci si ferma, e la strada li rimette com'erano.
    const PacchettoInMemoria tolta = fino_in_fondo(spostata, "togli-deviazione", di_linea("CL-000004", "", "", 1), {},
                                                   "kzero correggi-turno --turno T-DUE --versione 2, con \"inizio: F-CASTELROVO-ALTO\"; e kzero correggi-turno --turno T-UNO --versione 2, con \"fine: F-CASTELROVO-ALTO\"");
    EXPECT_EQ(cosa_fa(tolta, "2027-02-10", "T-DUE"), cosa_fa(mandato(), "2027-02-10", "T-DUE"));
}

// Un cambio che non finisce: il comando del turno non ha --al; con "al" scritto prima della fine, o con una deviazione chiusa, ce l'ha. Sabotaggio: --al scritto per un cambio senza fine.
TEST(Strade, UnCambioSenzaFine) {
    const Cambia marzo = di_linea("CL-000004", "2027-03-01");
    const Righe tolta = con({"togli fermata: F-CASTELROVO-ALTO"}, kTuttaUno);
    fino_in_fondo(un_mezzo(), "cambia-corsa-linea", marzo, tolta, "kzero cambia-turno --turno T-UNO --dal 2027-03-01, con \"fine: F-PRADELLO\"");
    fino_in_fondo(un_mezzo(), "nuova-deviazione", di_linea("CL-000004", "2027-03-01"), con({"motivo: Lavori"}, tolta), "kzero cambia-turno --turno T-UNO --dal 2027-03-01, con \"fine: F-PRADELLO\"");
    fino_in_fondo(un_mezzo(), "nuova-deviazione", di_linea("CL-000004", "2027-03-01", "2027-06-10"), con({"motivo: Lavori"}, tolta), "kzero cambia-turno --turno T-UNO --dal 2027-03-01 --al 2027-06-10, con \"fine: F-PRADELLO\"");
}

// Due versioni del turno negli stessi giorni: un comando per versione, con --versione. Una versione che ha proprio quei giorni si corregge. Sabotaggi: senza --versione; cambia-turno dove serve
// correggi-turno.
TEST(Strade, LeVersioniDelTurno) {
    const PacchettoInMemoria martedi = del_turno(un_mezzo(), "cambia-turno", "--turno T-UNO --dal 2027-02-01 --giorni martedi", {"mezzo: ALFA-11"}).m;
    fino_in_fondo(martedi, "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaUno),
                  "kzero cambia-turno --turno T-UNO --versione 1 --dal 2027-02-10 --al 2027-02-19, con \"fine: F-PRADELLO\"; e kzero cambia-turno --turno T-UNO --dal 2027-02-16 --al 2027-02-16, con \"fine: "
                  "F-PRADELLO\"");
    // Il primo rifiuto da' una riga per turno, non per versione. Con la versione scritta: il messaggio dice di toglierla, perche' i numeri cambiano.
    const std::string primo = no(martedi, "nuova-deviazione", kQuattro, kSenzaFermata);
    C_E(primo, "\"turno T-UNO: pezzo: da LUOGO / a LUOGO\"; \"turno T-DUE: pezzo: da LUOGO / a LUOGO\"");
    NON_C_E(primo, "\"turno T-UNO versione");
    const std::string e = no(martedi, "nuova-deviazione", kQuattro, con(kSenzaFermata, {"turno T-UNO versione 1: pezzo: intera", "turno T-UNO versione 2: pezzo: intera", "turno T-DUE: non la fa"}));
    C_E(e, "poi ripetere questo comando con le righe del turno T-UNO scritte una volta sola e senza \"versione N\"");
    senza_errori(comando(segui_la_strada(martedi, e), "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaUno)).m, "senza versione");
    const PacchettoInMemoria sua = del_turno(un_mezzo(), "cambia-turno", "--turno T-UNO --dal 2027-02-10 --al 2027-02-19", {"nota: I giorni dei lavori"}).m;
    fino_in_fondo(sua, "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaUno), "kzero correggi-turno --turno T-UNO --versione 2, con \"fine: F-PRADELLO\"");
}

// Il turno lavora anche di sabato, la corsa no: due settimane sono due comandi; per tutta la stagione uno solo, con i giorni della settimana. Sabotaggi: un comando per settimana; anche il sabato.
TEST(Strade, IlTurnoCheLavoraAncheIlSabato) {
    const PacchettoInMemoria m = del_turno(un_mezzo(), "correggi-turno", "--turno T-DUE --versione 1", {"aggiungi attivita: PULIZIA / F-PRADELLO / 10:40-10:50"}).m;
    ASSERT_NE(cosa_fa(m, "2027-02-13", "T-DUE"), "il turno non c'e'");   // un sabato
    const Righe a_due = con(kSenzaFermata, kTuttaDue);
    fino_in_fondo(m, "nuova-deviazione", kQuattro, a_due, "kzero cambia-turno --turno T-DUE --dal 2027-02-10 --al 2027-02-12, con \"inizio: F-STAZIONE\"; poi lo stesso con --dal 2027-02-15 --al 2027-02-19");
    const std::string giorni = " --giorni \"lunedi, martedi, mercoledi, giovedi, venerdi\", con \"inizio: F-STAZIONE\"";
    fino_in_fondo(m, "nuova-deviazione", di_linea("CL-000004", "2027-02-10", "2027-03-05"), a_due, "kzero cambia-turno --turno T-DUE --dal 2027-02-10 --al 2027-03-05" + giorni);
    const PacchettoInMemoria dopo = fino_in_fondo(m, "nuova-deviazione", di_linea("CL-000004", "2027-03-01"), a_due, "kzero cambia-turno --turno T-DUE --dal 2027-03-01" + giorni);
    EXPECT_EQ(cosa_fa(dopo, "2027-03-06", "T-DUE"), cosa_fa(m, "2027-03-06", "T-DUE"));
    EXPECT_EQ(turno_json(dopo, "T-DUE").at("versioni").size(), 2u);
}

// I giorni della settimana bastano solo se nessun altro giorno del turno cade in quelli. Sabotaggio: si dicono lo stesso, e il comando prenderebbe un giorno che non c'entra.
TEST(Strade, IGiorniDellaSettimana) {
    std::set<Day> tutti, feriali;
    for (Day d = giorno("2027-03-01"); d <= giorno("2027-03-20"); ++d) {
        if (weekday_of(d) != Weekday::Sunday) tutti.insert(d);
        if (weekday_of(d) != Weekday::Sunday && weekday_of(d) != Weekday::Saturday) feriali.insert(d);
    }
    const auto w = api::turno_giorni::della_settimana(feriali, tutti);
    ASSERT_TRUE(w);
    EXPECT_EQ(api::turni::giorni_scritti(*w), "lunedi, martedi, mercoledi, giovedi, venerdi");
    feriali.erase(giorno("2027-03-10"));   // quel mercoledi' il turno c'e', e non va toccato
    EXPECT_FALSE(api::turno_giorni::della_settimana(feriali, tutti));
}

// Dentro il turno il capo non c'entra: resta la riga del viaggio, e nessun comando per il capo. Nemmeno dove il mezzo passa da un turno all'altro (test_orari_attorno.cpp, IlMezzoPassaAUnAltroTurno).
// Sabotaggio: la strada del capo data anche li'.
TEST(Strade, DentroIlTurnoNo) {
    // Il viaggio scritto a mano porta il mezzo a Lagobello, e la corsa dopo parte dalla stazione.
    const std::string e = no(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"),
                             {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turno T-PROVA: sostituisci VUOTO 06:30: attivita: VUOTO / F-PRADELLO / verso F-LAGOBELLO / 06:30-06:42 / km vuoti 13,5"});
    C_E(e, "K-CTR-256: Nel turno T-PROVA il mezzo e' a F-LAGOBELLO, ");
    C_E(e, "Come fare: nello stesso comando scrivere il viaggio che ci va, con le ore e i km veri (\"turno T-PROVA: aggiungi attivita: TIPO / F-LAGOBELLO / verso F-STAZIONE / ");
    NON_C_E(e, "da un'altra parte");
    EXPECT_TRUE(comandi_pronti(e).empty()) << e;
}

// C1 b: chi non la fa ha ancora delle attivita' che tengono il mezzo. La strada da' le righe per toglierle, e cosi' la corsa la fa l'altro. Sabotaggio: "togli" per un'attivita' che in quei giorni non c'e'.
TEST(Strade, ChiNonLaFaHaAncoraDelleAttivita) {
    const PacchettoInMemoria m = del_turno(un_mezzo(), "correggi-turno", "--turno T-DUE --versione 1",
                                     {"aggiungi attivita: A-PIEDI / F-CASTELROVO-ALTO / verso F-CASTELROVO-ALTO / 10:05-10:15", "aggiungi attivita: PULIZIA / F-PRADELLO / 10:40-10:50 / giorni sabato"}).m;
    const Righe stesse = con(kSenzaFermata, kTuttaUno);
    const std::string e = no(m, "nuova-deviazione", kQuattro, stesse), riga = "turno T-DUE: togli: A-PIEDI 10:05";
    C_E(e, "K-ERR-078");
    C_E(e, "K-CTR-064");
    C_E(e, "Come fare: se il turno T-DUE in quei giorni non fa nemmeno l'attivita' che gli resta, lo stesso comando con in piu' la riga \"" + riga + "\"; oppure se il turno T-UNO non puo' farla");
    NON_C_E(e, "PULIZIA");   // di sabato: in quei giorni non c'e'
    // Scritta la riga resta il capo del turno, e anche quella strada va fino in fondo. Con il capo scritto per primo e' lo stesso.
    const PacchettoInMemoria dopo = fino_in_fondo(m, "nuova-deviazione", kQuattro, con(stesse, {riga}), "kzero cambia-turno --turno T-UNO --dal 2027-02-10 --al 2027-02-19, con \"fine: F-PRADELLO\"");
    const PacchettoInMemoria capo = del_turno(m, "cambia-turno", "--turno T-UNO --dal 2027-02-10 --al 2027-02-19", {"fine: F-PRADELLO"}).m;
    C_E(no(capo, "nuova-deviazione", kQuattro, stesse), "con in piu' la riga \"" + riga + "\"");
    senza_errori(comando(capo, "nuova-deviazione", kQuattro, con(stesse, {riga})).m, riga);
    EXPECT_EQ(cosa_fa(dopo, "2027-02-10", "T-UNO"), "C-CL-000004-D1 10:00-10:27");
    EXPECT_FALSE(contiene(cosa_fa(dopo, "2027-02-10", "T-DUE"), "A-PIEDI"));
    EXPECT_TRUE(contiene(cosa_fa(dopo, "2027-02-22", "T-DUE"), "A-PIEDI"));
    // Spostata da un'altra riga: la riga da togliere prende il suo posto.
    C_E(no(m, "nuova-deviazione", kQuattro, con(stesse, {"turno T-DUE: orario: A-PIEDI 10:05 / 10:06-10:16"})), "con in piu' la riga \"" + riga + "\" (al posto della riga 5)");
}

// K-014: un errore che dipende dal tipo di servizio si conta soltanto, e la strada non nomina il turno con le sue attivita'. Oggi nessun comando arriva a darne uno su un turno che non la fa:
// la prova lo scrive a mano. Sabotaggio: "togli" detto per un errore riservato.
TEST(Strade, TogliNonDiceUnDatoRiservato) {
    const Lettura l = lettura(un_mezzo());
    api::seguono::Esito e;
    api::seguono::Voce x;
    x.turno = "T-DUE";
    x.non_la_fa = true;
    x.da_togliere = {{"togli: A-PIEDI 10:05", 0, {giorno("2027-02-10")}}};
    e.voci = {x};
    Problem p;
    p.check = Check::VehicleWithoutUseForService;
    Param giorni;
    giorni.name = "giorni";
    giorni.kind = Param::Kind::Days;
    giorni.days = {giorno("2027-02-10")};
    Param turno;
    turno.name = "turno";
    turno.text = "T-DUE";
    p.params = {turno, giorni};
    p.by_service_kind = true;
    EXPECT_EQ(api::strade::dei_turni({p}, l, e, {false, false}), "");
    C_E(api::strade::dei_turni({p}, l, e, {true, true}), "\"turno T-DUE: togli: A-PIEDI 10:05\"");
    // Un altro giorno: quell'attivita' non c'entra. Sabotaggio: "togli" per un'attivita' che in quei giorni non c'e'.
    p.params[1].days = {giorno("2027-02-11")};
    EXPECT_EQ(api::strade::dei_turni({p}, l, e, {true, true}), "");
}

// Le attivita' che servono un'altra corsa del turno restano: la corsa si fa. T-DUE ha anche la corsa di CL-000003, spostata al pomeriggio. Sabotaggio: "togli" anche per il viaggio di quella corsa.
TEST(Strade, LeAttivitaDiUnAltraCorsaRestano) {
    PacchettoInMemoria m = del_turno(un_mezzo(), "correggi-turno", "--turno T-SOLO --versione 1", {"togli: C-CL-000003", "aggiungi attivita: PULIZIA / F-PRADELLO / 09:00-09:25"}).m;
    m = comando(m, "correggi-corsa-linea", di_linea("CL-000003", "", "", 0, 1), {"orario: F-STAZIONE 15:00", "orario: F-PRADELLO 15:27"}).m;
    m = del_turno(m, "correggi-turno", "--turno T-DUE --versione 1",
                  {"aggiungi attivita: VUOTO / F-PRADELLO / verso F-CASTELROVO-ALTO / 10:30-10:40 / km vuoti 5 / serve a C-CL-000004", "aggiungi attivita: PULIZIA / F-CASTELROVO-ALTO / 10:45-10:55",
                   "aggiungi attivita: VUOTO / F-CASTELROVO-ALTO / verso F-STAZIONE / 14:30-14:50 / km vuoti 8 / serve a C-CL-000003", "aggiungi corsa: C-CL-000003"}).m;
    const std::string e = no(m, "nuova-deviazione", kQuattro, con(kSenzaFermata, kTuttaUno));
    C_E(e, "K-CTR-256");
    C_E(e, "se il turno T-DUE in quei giorni non fa nemmeno l'attivita' che gli resta, lo stesso comando con in piu' la riga \"turno T-DUE: togli: PULIZIA 10:45\"");
    NON_C_E(e, "togli: VUOTO");
}

namespace {

// T-PROVA, minimo 3, la deviazione 10-19 febbraio "come proposto": PRESA e VUOTO hanno le ore della deviazione e quelle di sempre.
const PacchettoInMemoria& deviata() {
    static const PacchettoInMemoria m = comando(azienda(mandato(), 3), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    return m;
}

const Cambia kTolta = [](auto& p) {
    di_linea("CL-000001", "", "", 1)(p);
    p.righe_dei_turni = true;
};

}  // namespace

// C1 c: la riga a mano cambierebbe anche gli altri giorni. Il rifiuto da' il comando intero, con le date e le righe, anche per la presa che segue attaccata; poi lo stesso comando senza la riga.
// Sabotaggio: la presa manca nelle righe.
TEST(Strade, LeOreScrittePrimaNelTurno) {
    const std::string e = no(deviata(), "togli-deviazione", kTolta, {"turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53"});
    C_E(e, "K-ERR-076");
    C_E(e, " giorni il turno T-PROVA fa la stessa corsa C-CL-000001, e la riga cambierebbe anche quelli: prima cambiare il turno solo per questi giorni (kzero cambia-turno --turno T-PROVA --dal 2027-02-10 --al "
           "2027-02-19, con \"orario: PRESA 05:40 / 05:35-05:45\" e \"orario: VUOTO 05:50 / 05:45-05:53\"), poi ripetere questo comando senza la riga 1. Niente e' cambiato.");
    const PacchettoInMemoria dopo = comando(segui_la_strada(deviata(), e), "togli-deviazione", di_linea("CL-000001", "", "", 1)).m;
    senza_errori(dopo, e);
    for (const char* x : {"PRESA 05:35-05:45", "VUOTO 05:45-05:53", "C-CL-000001 06:03"}) EXPECT_TRUE(contiene(cosa_fa(dopo, "2027-02-10", "T-PROVA"), x)) << x << " in " << cosa_fa(dopo, "2027-02-10", "T-PROVA");
    EXPECT_EQ(cosa_fa(dopo, "2027-02-22", "T-PROVA"), cosa_fa(deviata(), "2027-02-22", "T-PROVA"));
    // Una deviazione chiusa che arriva all'ultimo giorno del turno: il comando finisce con lei. Sabotaggio: senza --al, perche' la corsa di sempre non ha una fine.
    const PacchettoInMemoria ultima = comando(azienda(mandato(), 3), "nuova-deviazione", di_linea("CL-000001", "2027-06-01", "2027-06-10"), {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    C_E(no(ultima, "togli-deviazione", kTolta, {"turno T-PROVA: orario: VUOTO 05:50 / 05:45-05:53"}), "(kzero cambia-turno --turno T-PROVA --dal 2027-06-01 --al 2027-06-10, con ");
}

// Lo stesso quando le ore le proporrebbe il programma: tolta la deviazione la corsa riparte prima, con meno minuti del minimo, ma spostare il viaggio cambierebbe anche gli altri giorni.
TEST(Strade, LaPropostaCheCambierebbeGliAltriGiorni) {
    const PacchettoInMemoria m = comando(azienda(mandato(), 10), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 06:13"}).m;
    const std::string strada = "prima cambiare il turno solo per questi giorni (kzero cambia-turno --turno T-PROVA --dal 2027-02-10 --al 2027-02-19, con \"orario: PRESA 05:40 / 05:35-05:45\" e \"orario: VUOTO 05:50 / "
                               "05:45-05:53\"), poi ripetere questo comando ";
    const std::string e = no(m, "togli-deviazione", kTolta);
    C_E(e, "K-ERR-083");
    C_E(e, " giorni il turno fa la stessa corsa con quelle ore, e cambierebbero anche li': " + strada + "com'e'.");
    senza_errori(comando(segui_la_strada(m, e), "togli-deviazione", kTolta).m, e);
    // Con "turni: come proposto" la riga non serve piu', e il messaggio lo dice.
    const std::string f = no(m, "togli-deviazione", kTolta, {"turni: come proposto"});
    C_E(f, strada + "senza la riga 1.");
    senza_errori(comando(segui_la_strada(m, f), "togli-deviazione", kTolta).m, f);
}
