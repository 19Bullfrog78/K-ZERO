#pragma once
// K-Zero - il numero dei disabili della scheda servizio contro le schede utente legate (K-043): per ogni versione di scheda servizio (del
// committente o della ditta) le persone delle schede utente legate, con due misure, e l'avviso K-CTR-249 quando il numero scritto sulla scheda
// (la voce "Disabili:") non torna. Nessun testo: i problemi hanno il loro codice (catalogo dell'API).
//
// Regole (DECISIONI.md, K-043):
// - la fonte vera sono le schede utente legate: il numero della scheda si confronta, non si corregge e non si usa mai per contare;
// - i giorni delle due misure: quelli in cui la versione conta e gira (PointsCalendar::runs, con i conti delle schede della ditta) ed e' in
//   vigore almeno una versione di scheda persona dello stesso committente e della stessa azienda del contratto (link_same_client_and_company).
//   Una versione senza nessun giorno cosi' non ha conti e nessun confronto;
// - le persone: quelle di linked_on_board (la persona di oggi, seguendo le unioni; i giorni da decidere e quelli bloccati compresi; sulla B
//   della catena quando la parte B vale; sulla A anche con l'altra ditta), una volta sola anche con due schede persona;
// - TUTTE: le persone diverse legate alla versione in almeno uno di quei giorni; INSIEME: per ogni persona il periodo dal primo all'ultimo
//   giorno in cui e' legata alla versione, e il massimo, giorno per giorno, delle persone il cui periodo comprende il giorno;
// - i conti non dipendono mai dal numero scritto, dal periodo del comando ne' dall'utente: sempre sul periodo del pacchetto;
// - K-CTR-249, un avviso per versione e solo con il numero scritto: variante 0 se il numero e' piu' di TUTTE, variante 1 se e' meno di INSIEME
//   (anche 0), con il primo giorno in cui INSIEME e' raggiunto. Le due varianti non escono mai insieme (INSIEME non supera TUTTE).
// Fuori da compute_seats e da check_seats: kzero controlla la chiama accanto a check_seats, kzero posti-liberi la chiama a parte.

#include <map>
#include <optional>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"
#include "punti.hpp"

namespace kzero {

// I controlli che check_disabled_count puo' dare (verificati alla compilazione: has_check).
inline constexpr Check kDisabledCountChecks[] = {Check::DisabledCountMismatch};

// I conti di una versione di scheda servizio (nessun valore: nessun giorno con una scheda persona dello stesso committente e della stessa
// azienda in vigore, quindi nessun confronto).
struct DisabledCount {
    std::optional<int> all;               // TUTTE
    std::optional<int> together;          // INSIEME
    std::optional<Day> together_from;     // il primo giorno in cui INSIEME e' raggiunto (con INSIEME almeno 1)
};
using DisabledCounts = std::map<const CardVersion*, DisabledCount>;

// I conti di ogni versione di ogni scheda servizio del pacchetto, sul periodo del pacchetto (cal: i calendari dei punti dello stesso pacchetto).
DisabledCounts disabled_counts(const Package& p, const Index& idx, const PointsCalendar& cal);

// K-CTR-249 per ogni versione con il numero scritto e i conti (in ordine di scheda e di versione).
void disabled_count_problems(const Package& p, const DisabledCounts& counts, std::vector<Problem>& out);

// kzero controlla: i conti e K-CTR-249 di tutto il pacchetto.
void check_disabled_count(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
