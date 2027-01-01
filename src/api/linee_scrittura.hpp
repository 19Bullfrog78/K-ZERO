#pragma once
// K-Zero API - le linee (K-045): come il registro (linee.json) diventa servizi, gruppi, corse, calendari e gruppi di servizi nei file del
// pacchetto, il registro come documento, e il confronto degli elementi del pacchetto con quelli che il registro da' (K-CTR-251, in kzero
// controlla). Una regola sola, usata per scrivere e per controllare.

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "lettore.hpp"
#include "linee.hpp"

namespace kzero::api::linee {

inline constexpr const char* kFile = "linee.json";
inline constexpr int kVersione = 4;   // un comando scrive sempre questa; la 1 (prima dei cambi temporanei), la 2 (prima della conferma, K-048) e la 3 (prima delle fermate di prima, K-049) si leggono ancora

// Gli elementi che il registro da', nell'ordine del registro (codice, elemento). Una linea senza versioni di corsa non ha elementi.
struct Elementi {
    std::vector<std::pair<kzero::Code, JsonDati>> servizi, corse, calendari;
    // Per ogni lotto del registro i servizi delle sue linee (vuoto: in gruppi_servizi.json non c'e' niente da scrivere).
    std::map<kzero::Code, std::vector<kzero::Code>> lotti;
};
Elementi elementi(const kzero::LineRegister& r);

// I campi di un calendario che il registro scrive, e che si confrontano (K-CTR-251 e quello che e' scritto a mano).
JsonDati calendario_comune(const JsonDati& c);

// Quello che la corsa fa in una versione o in una deviazione, senza i codici degli elementi: per vedere se sono uguali.
JsonDati contenuto(const kzero::LineTripBody& v);

// Quando, con quale riferimento e da chi, come lo scrivono le linee e i preavvisi (K-048); con i nomi dei campi: anche per "tolte" e "tolti".
JsonDati segno(const kzero::LineMark& m);
JsonDati conferma(const kzero::LineConfirmation& c);
void con_scelte(JsonDati& j, const kzero::CancelledChoices& c);   // solo quelle fatte
void con_correzioni(JsonDati& j, const std::vector<kzero::LineEdit>& v);

// linee.json.
JsonDati registro(const kzero::LineRegister& r);

// I file che cambiano passando dal registro "prima" al registro "dopo": linee.json e gli elementi diversi. Quello che il registro non conosce
// (es. i posti minimi scritti a mano sul servizio, i servizi di un lotto che non sono linee) non si tocca mai.
std::map<std::string, JsonDati> documenti_dopo(const Lettura& vecchia, const kzero::LineRegister& prima, const kzero::LineRegister& dopo);

// K-CTR-251: gli elementi del pacchetto diversi da quelli del registro, o mancanti. Solo i dati comuni: mai il tipo (K-017).
std::vector<kzero::Problem> controlla_elementi(const Lettura& l);

}  // namespace kzero::api::linee
