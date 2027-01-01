#pragma once
// K-Zero API - i problemi di kzero controlla che un comando farebbe nascere (K-045 le linee, K-047 i turni), e come si dicono in un rifiuto.

#include <string>
#include <vector>

#include "lettore.hpp"

namespace kzero::api {

// Lo stesso problema in due pacchetti ha la stessa chiave: il controllo e gli elementi, non la posizione ne' i giorni.
std::string chiave_di(const kzero::Problem& p);

// Quelli che ci sono dopo e non prima. Un problema e' lo stesso di prima se ha lo stesso controllo e gli stessi elementi, non la stessa posizione (togliendo un elemento le
// posizioni scorrono). Uno che c'era gia' in altri giorni e' nuovo per i giorni in piu'. avvisi: anche gli avvisi, non solo gli errori.
std::vector<kzero::Problem> problemi_nuovi(const Lettura& prima, const Lettura& dopo, bool avvisi);

// I problemi nel messaggio di un rifiuto, con la regola di rifiuti.hpp (K-046): le opzioni del comando, in anteprima e con --scrivi, dicono quale errore e' e i nomi; senza
// opzioni gli elementi solo con il codice, e quelli che rivelano un dato particolare si contano soltanto. Fermano tutti allo stesso modo.
std::string problemi_di_un_rifiuto(const std::vector<kzero::Problem>& v, const Lettura& l, const Visibilita& vista);

}  // namespace kzero::api
