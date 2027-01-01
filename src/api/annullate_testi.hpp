#pragma once
// K-Zero API - come si dicono le corse annullate (K-048): lo stesso testo in kzero giornata, kzero turni e nei comandi. Il documento JSON prima, il testo da quello.
// Mai "NON SI FA" senza una conferma scritta: l'autista si presenta comunque. Mai niente che faccia credere che qualcuno e' stato avvisato: il programma non avvisa nessuno.

#include <string>
#include <vector>

#include "turni.hpp"
#include "vista.hpp"

namespace kzero::api::annullate {

const char* stato(kzero::CancelState s);   // "non_si_fa", "senza_conferma", "fermata_a_mano", "da_riorganizzare"
const char* titolo(kzero::CancelState s);  // "NON SI FA", "SENZA CONFERMA", "SENZA CONFERMA", "DA RIORGANIZZARE"

// Una corsa annullata: la corsa di linea, le ore, il motivo, chi l'ha decisa e confermata, e il comando che serve (vuoto se non ne serve nessuno).
Json corsa_json(const kzero::Cancellation& c, const kzero::Trip& t, kzero::Minutes start, kzero::Minutes end, kzero::Day d);
std::string corsa_testo(const Json& c);   // una riga, dallo stesso documento

// Il turno di quel giorno: le corse annullate, l'orario spostato o no (e perche'), "senza corse". Vuoto (null) se non c'e' niente di annullato. personali: si dice anche il motivo di
// un'assenza e chi e' occupato.
Json turno_json(const kzero::ShiftDay& sd, bool personali);
// Chi fa il turno, nelle frasi: "l'autista", o "chi fa il turno" se e' il turno di un assistente (M1).
const char* chi_lo_fa(kzero::ShiftRole r);
std::vector<std::string> turno_testo(const Json& t, const std::string& chi);   // le righe in testa al turno
// Nessuna corsa quel giorno, tutte annullate con la conferma, e chi fa il turno viene lo stesso perche' lo dice la scelta.
bool viene_a_disposizione(const Json& t);

// "PRESA 05:40" e la riga intera di un'attivita', per i comandi pronti.
std::string ora(kzero::Minutes m);

}  // namespace kzero::api::annullate
