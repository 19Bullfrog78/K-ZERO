#pragma once
// K-Zero API - schede dei servizi (K-021): come una versione di una scheda diventa servizio, gruppo, corsa e calendario nei file del
// pacchetto (docs/formato-dati.md, "schede_servizi.json"), il registro delle schede come documento, e il confronto degli elementi del
// pacchetto con quelli che la scheda da' (K-CTR-170, in kzero controlla). Una regola sola, usata per scrivere e per controllare.

#include <string>
#include <vector>

#include "lettore.hpp"
#include "schede.hpp"
#include "schede_ditta.hpp"

namespace kzero::api::schede {

inline constexpr const char* kFile = "schede_servizi.json";
// K-023: il motivo delle sospensioni del calendario fatte dalle interruzioni di una scheda.
inline constexpr const char* kMotivoInterruzione = "Interruzione della scheda";

struct Elementi {
    JsonDati servizio;     // con il gruppo dentro (domanda.gruppi)
    JsonDati corsa;
    JsonDati calendario;
};
// Gli elementi di una versione (i codici sono quelli della versione). pr: il profilo (nullptr per una scheda della ditta, K-029). Il
// calendario non ha le sospensioni dei conti (aggiungi_conti).
Elementi elementi(const kzero::ServiceCard& s, const kzero::CardVersion& v, const kzero::CardProfile* pr, const kzero::Index& idx);
// K-029: i motivi fissi delle sospensioni dei conti nel calendario di una versione: sostituita da una scheda della ditta, o (scheda della
// ditta) fuori per una scelta "vale il committente". Seguiti dal codice della scheda.
inline constexpr const char* kMotivoSostituita = "Sostituita dalla scheda della ditta ";
inline constexpr const char* kMotivoScelta = "Fuori dai conti: vale la scheda del committente ";
// Mette nel calendario (il JSON di calendari.json) le sospensioni dei conti della versione al posto di quelle di prima (solo quelle con i
// motivi fissi: le altre restano). Restituisce vero se il calendario cambia.
bool aggiungi_conti(JsonDati& calendario, const kzero::CardVersion& v, const kzero::CardCounting& conti);
// K-029: il pacchetto con le sospensioni dei conti di tutti i calendari delle versioni (del committente e della ditta) rifatte dai conti
// di oggi; lo stesso pacchetto se niente cambia. Una regola sola per tutti i comandi che cambiano i conti.
Lettura con_conti(const Lettura& l);
// Una casa porta a porta senza dati personali (solo il codice e il tipo), per luoghi.json.
JsonDati casa(const kzero::Code& codice);

// Il documento schede_servizi.json.
JsonDati registro(const std::vector<kzero::ServiceCard>& schede, const std::vector<kzero::RemovedCardVersions>& tolte);

// Il pacchetto in chiaro, in memoria, con alcuni file cambiati. Un documento preparato dal programma che non rispetta lo schema e'
// un errore del programma (uscita 3), mai un pacchetto scritto a meta'.
Lettura con_documenti(const Lettura& vecchia, const std::map<std::string, JsonDati>& documenti);

// I documenti del pacchetto dopo una lettura delle schede (merge) o dopo averne tolta una (removal): elementi nuovi aggiunti, quelli
// delle versioni tolte tolti, i calendari accorciati (o ripresi) con la loro fine, le case nuove, il registro.
std::map<std::string, JsonDati> documenti_dopo(const Lettura& vecchia, const std::vector<kzero::ServiceCard>& schede,
                                               const std::vector<kzero::RemovedCardVersions>& tolte,
                                               const std::vector<std::pair<kzero::Code, int>>& aggiunte,
                                               const std::vector<kzero::CardVersion>& via,
                                               const std::vector<kzero::CardsMerge::Cut>& fini, const std::vector<kzero::Code>& case_nuove);

// K-CTR-170: gli elementi di ogni versione del registro confrontati con quelli che la scheda da' (i dati comuni che vengono dalla
// scheda: niente tipo, pedana, nome, liberta' oraria, codici esterni, che dipendono dal profilo o sono riservati).
std::vector<kzero::Problem> controlla_elementi(const Lettura& lettura);

// K-CTR-178 (K-024, D8): ogni profilo di profili_schede.json alla versione 1 o 2, di qualsiasi tipo: il tipo che da' ai servizi e' un
// dato comune (dalla versione 3 e' particolare). Il messaggio non dice il tipo.
std::vector<kzero::Problem> controlla_profili(const Lettura& lettura);

}  // namespace kzero::api::schede
