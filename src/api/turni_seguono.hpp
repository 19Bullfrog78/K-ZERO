#pragma once
// K-Zero API - i turni seguono le linee (K-049). Quando una corsa di linea cambia, per sempre (una versione) o per un po' (una deviazione), ogni turno che la faceva la fa ancora, con lo
// stesso comando: una conferma sola, linea e turni insieme o niente. Le regole (docs/formato-dati.md, "I turni seguono le linee"):
// - nella STESSA versione del turno si aggiunge la corsa nuova, senza togliere quella di prima: le date le tiene solo la linea, e accorciando, riaprendo o togliendo una deviazione il
//   turno torna giusto da solo. Niente versioni nuove del turno;
// - si guarda chi faceva la corsa quel giorno, prima del comando: un turno che non la faceva non la prende;
// - la corsa entra in una versione del turno, non in un giorno: se cosi' finirebbe anche in giorni che sono di un altro turno, ci si ferma, con la strada;
// - di chi e' un giorno lo dice sempre giorni_corse.hpp (anche se la corsa quel giorno e' annullata).

#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "lettore.hpp"
#include "linee.hpp"
#include "turni_righe.hpp"
#include "vista.hpp"

namespace kzero::api::seguono {

// Le righe dei turni nel comando della linea: "turno T-SOLO: non la fa", "turno T-UNO versione 2: pezzo: da F-STAZIONE / a F-NUOVA".
struct Riga {
    enum class Cosa { NonLaFa, Pezzo };
    Cosa cosa = Cosa::NonLaFa;
    kzero::Code turno;
    int versione = 0;            // 0: tutte quelle che seguono
    kzero::ShiftTrip pezzo;      // Pezzo: da e a (vuoti: la corsa intera)
    int numero = 0;              // la riga dell'ingresso
};
// "turno T-MATT: orario: VUOTO 05:50 / 05:45-05:53", "turno T-MATT versione 2: togli: PRESA 05:40": gli orari attorno alla corsa (orari_attorno.hpp).
struct RigaDellAttivita {
    kzero::Code turno;
    int versione = 0;
    turni::Pezzo pezzo;          // con il numero della riga dell'ingresso
};
struct Divise {
    std::vector<std::string> linea;   // le righe della linea
    std::vector<int> numeri;          // e dove stavano nell'ingresso
    std::vector<Riga> turni;
    std::vector<RigaDellAttivita> attivita;
    int come_proposto = 0, margine = 0;   // "turni: come proposto", "margine: accettato": la riga dell'ingresso (0: non c'e')
};
// Una riga scritta male: turni::RigaSbagliata (K-ERR-050).
Divise dividi(const std::vector<std::string>& righe);

// Con "non la fa": la riga che toglie anche un'attivita' che resta ("togli: A-PIEDI 10:05"), e la riga del comando che la cambia gia' (0: nessuna).
struct Togliere {
    std::string riga;
    int al_posto_di = 0;
    std::set<kzero::Day> giorni;   // in cui c'e'
};
// Un turno che segue (o che non la fa): una voce per versione del turno e corsa nuova.
struct Voce {
    kzero::Code turno;
    int versione = 0;
    bool una_sola = true;               // il turno ha una versione sola
    kzero::ShiftRole ruolo = kzero::ShiftRole::Driver;
    kzero::Code corsa, al_posto_di;     // in corse.json: la corsa di quei giorni, quella che faceva prima
    bool non_la_fa = false;
    bool deviazione = false;            // la corsa e' una deviazione, non una versione
    bool torna = false;                 // finita una deviazione torna la corsa di sempre: le ore di prima non sono quelle "di solito"
    bool aggiunta = false;              // la corsa l'ha messa nel turno questo comando (se no il turno l'aveva gia')
    std::vector<std::string> pezzi;     // "da F-STAZIONE a F-NUOVA"; vuoto: la corsa intera
    std::vector<std::string> restano;   // con non_la_fa: le attivita' che si fanno lo stesso
    std::vector<Togliere> da_togliere;  // le stesse, come si indicano in questo comando (orari_attorno.hpp)
    std::set<kzero::Day> giorni;        // nel periodo del pacchetto
};
// Lo stesso per chi guarda gli orari: la versione del turno (i posti in Package::shifts), la corsa, e per ogni giorno cambiato quella che faceva prima (dopo un periodo fermo l'ultima;
// vuota: nessuna). Anche fuori dal periodo del pacchetto.
struct Cambio {
    std::size_t turno = 0, versione = 0;
    kzero::Code corsa;
    bool non_la_fa = false;
    std::map<kzero::Day, kzero::Code> prima;
};
struct Esito {
    std::optional<JsonDati> documento;  // turni.json nuovo; vuoto: nessun turno cambia
    std::vector<Voce> voci;
    std::vector<Cambio> cambi;
    std::set<kzero::Code> linee;        // le corse di linea che cambiano (CL-000001)
};
// Il comando si ferma: il messaggio dice perche' e la strada.
struct Ferma : std::runtime_error {
    Ferma(bool scelta_, const std::string& m) : std::runtime_error(m), scelta(scelta_) {}
    bool scelta;   // K-ERR-083: basta una riga in piu' nello stesso comando; se no K-ERR-076
};
// vecchia: prima del comando; nuova: con le linee gia' cambiate e i turni ancora com'erano.
Esito segui(const Lettura& vecchia, const Lettura& nuova, const std::vector<Riga>& righe, const kzero::LineMark& segno);

// Con "non la fa": le attivita' che in quei giorni si fanno lo stesso, lette dal turno finito (dopo le righe che le tolgono o le spostano).
void che_cosa_resta(Esito& e, const kzero::Package& finito);

// orari: quello che cambia attorno alla corsa, per ogni voce (orari_attorno.hpp).
Json voci_json(const Esito& e, const std::vector<Json>& orari);
std::string voci_testo(const Esito& e, const std::vector<std::string>& orari);

}  // namespace kzero::api::seguono
