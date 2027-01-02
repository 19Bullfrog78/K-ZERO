// K-Zero - la strada di ogni rifiuto dei turni che seguono le linee, eseguita come e' scritta (K-049, correzioni C1). Dati inventati (seguono_prove.hpp).
#include "seguono_prove.hpp"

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

// Dentro il turno il capo non c'entra: resta la riga del viaggio, e nessun comando per il capo. Nemmeno dove il mezzo passa da un turno all'altro (test_orari_attorno.cpp, IlMezzoPassaAUnAltroTurno). Sabotaggio: la strada del capo data anche li'.
TEST(Strade, DentroIlTurnoNo) {
    const Righe da_lagobello = {"togli fermata: F-STAZIONE", "aggiungi fermata prima F-CASTELROVO-ALTO: 06:05 / F-LAGOBELLO"};
    NON_C_E(no(mandato(), "cambia-corsa-linea", di_linea("CL-000001", "2027-03-01"), da_lagobello), "comincia o finisce da un'altra parte");
}
