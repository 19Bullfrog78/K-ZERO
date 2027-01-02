#pragma once
// K-Zero API - gli orari attorno alla corsa (K-049, punto 2). Quando un turno segue una corsa di linea con altri orari, quello che le sta attorno puo' non tornare piu': un viaggio a vuoto
// ancora in strada, una presa troppo tardi, il mezzo in un altro posto. Le regole (docs/formato-dati.md, "Gli orari attorno alla corsa"):
// - ci si ferma se la corsa si accavalla con una cosa vera del turno, se il luogo prima o dopo tornava e non torna piu', o se i minuti prima della partenza sono meno di quelli scritti
//   dall'azienda E meno di prima. Quello che era gia' cosi' non ferma. Chi non ha scritto un minimo si ferma solo per le prime due;
// - un'attesa attaccata alla corsa si accorcia o si allunga da sola: quali attivita' lo fanno lo scrive l'azienda (ActivityType::adapts);
// - il programma propone gli orari con le durate gia' scritte e una persona li conferma: mai una durata inventata, mai un'altra corsa, una riserva o un altro turno spostati;
// - quello che si sposta si sposta solo nei giorni della corsa nuova ("vale con", "non vale con"), anche se l'orario lo scrive una persona.

#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "lettore.hpp"
#include "turni_seguono.hpp"

namespace kzero::api::attorno {

using Ore = std::pair<kzero::Minutes, kzero::Minutes>;

// Un'attivita' che in quei giorni ha altre ore.
struct Spostata {
    std::string attivita;             // "VUOTO"
    kzero::Code luogo;
    std::optional<Ore> prima, adesso;   // vuota: non c'era, non c'e'
};
// Quanti minuti restano prima della partenza (dal primo passaggio del SUO pezzo).
struct Partenza {
    kzero::Code corsa, luogo;
    kzero::Minutes ora = 0;
    std::optional<int> prima;         // vuoto: prima non c'era niente da confrontare
    int adesso = 0;
};
// La corsa aspetta piu' di prima: si dice in evidenza, con le righe per partire dopo (o tornare prima).
struct Attesa {
    bool dopo = false;                // dopo la corsa
    kzero::Code luogo;
    kzero::Minutes ora = 0;
    int prima = 0, adesso = 0;
    std::string riga;                 // per lo stesso comando: "turno T-PROVA: orario: VUOTO 05:50 / 05:55-06:03"; vuota: non si puo' spostare niente
    std::vector<std::string> correggi;   // dopo --scrivi: le righe di kzero correggi-turno
};
struct Orari {
    std::set<kzero::Day> giorni;
    std::optional<Ore> turno_prima;   // dalle alle, com'era con la corsa di prima
    Ore turno;
    std::vector<Partenza> partenze;
    std::vector<Attesa> attese;
    std::vector<Spostata> spostate;
};
struct Esito {
    std::optional<JsonDati> documento;   // turni.json con gli orari nuovi; vuoto: non cambia niente
    std::map<std::tuple<kzero::Code, int, kzero::Code>, std::vector<Orari>> orari;   // turno, versione, corsa
    std::map<std::tuple<kzero::Code, int, kzero::Code>, std::vector<seguono::Togliere>> da_togliere;   // di chi non la fa
};

// Un turno in cui gli orari non tornano.
struct Situazione {
    kzero::Code turno, corsa;
    int versione = 0;
    bool una_sola = true;
    std::set<kzero::Day> giorni, tutti;   // quelli in cui non torna; tutti quelli che cambiano nel turno
    std::vector<std::string> cosa;      // che cosa non torna
    bool solo_minuti = false;           // basta "margine: accettato"
    std::vector<Spostata> proposta;     // vuota: nessuna
    std::vector<std::string> orari;     // le stesse ore, scritte a mano: "orario: VUOTO 05:50 / 05:48-05:56"
    std::string perche_no;              // perche' non c'e' una proposta
    bool prima_il_turno = false;        // le ore si scrivono prima nel turno (perche_no da' il comando), poi si ripete questo
    std::vector<std::string> a_mano;    // le righe da completare (un altro luogo: la durata non si inventa)
    bool puo_non_farla = true;
};
struct Ferma : std::runtime_error {
    explicit Ferma(std::vector<Situazione> s, JsonDati d) : std::runtime_error("gli orari attorno alla corsa"), situazioni(std::move(s)), con_le_proposte(std::move(d)) {}
    std::vector<Situazione> situazioni;
    JsonDati con_le_proposte;           // turni.json con le proposte scritte: chi chiama guarda se nascono errori
};

// nuova: con le linee e i turni che seguono. Una riga che non va: seguono::Ferma.
Esito sistema(const Lettura& vecchia, const Lettura& nuova, const seguono::Esito& chi, const seguono::Divise& righe, const kzero::LineMark& segno);

// Il rifiuto intero. con_righe: il comando legge le righe solo con --righe.
std::string rifiuto(const std::vector<Situazione>& s, bool con_righe);
// Le ore di una voce di "I TURNI CHE SEGUONO" (scritto: dopo --scrivi il comando della linea non si puo' ripetere).
std::string testo(const std::vector<Orari>& v, const seguono::Voce& chi, bool scritto);
Json json(const std::vector<Orari>& v, const seguono::Voce& chi, bool scritto);
// Le ore di ogni voce, nello stesso ordine: i giorni divisi tra le voci della stessa corsa.
std::vector<std::vector<Orari>> per_voce(const Esito& e, const seguono::Esito& chi);

}  // namespace kzero::api::attorno
