#pragma once
// K-Zero API - perche' un turno e' scoperto o senza mezzo (K-014, K-017): un testo solo per kzero giornata e per la corsa che torna ma nessuno la fa (ritorni.hpp, K-048). Chi puo'
// leggerlo lo dice motivo_dei_turni_riservato (riservatezza.hpp), come per K-CTR-078 e 079: senza i dati particolari lo stesso testo per ogni causa, perche' un testo a parte solo per le
// cause che dipendono dal tipo di servizio direbbe proprio quello. I fatti sulle persone (assenze, disponibilita', abilitazioni) si dicono solo con i dati personali.

#include <string>

#include "lettore.hpp"
#include "turni.hpp"

namespace kzero::api::motivi {

enum class Motivo { Visibile, Riservato, NonVerificato };
Motivo motivo_dei_turni(const Lettura& lettura, const Visibilita& visibilita);

// Quello che si dice al posto del motivo: "il motivo e' riservato, perche' puo' dipendere ..." (Visibile: vuoto).
std::string senza_motivo(Motivo m);

// "P-A", oppure "P-A (Rossi Mario)" con i dati personali.
std::string rif_persona(const kzero::Person& x, bool personali);
std::string rif_mezzo(const kzero::Vehicle& v);

// Senza il punto finale. Il rimedio (un'assegnazione del giorno) c'e' quando un fatto impedisce la persona o il mezzo previsti: lo aggiunge chi scrive.
std::string perche_scoperto(const kzero::ShiftDay& sd, Motivo m, bool personali);
std::string perche_senza_mezzo(const kzero::ShiftDay& sd, Motivo m, bool personali);

}  // namespace kzero::api::motivi
