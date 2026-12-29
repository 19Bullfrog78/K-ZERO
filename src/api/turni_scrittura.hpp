#pragma once
// K-Zero API - i turni (K-047): turni.json come lo scrivono i comandi (sempre la versione 2), dal modello del nucleo. Un file della versione 1 passa alla 2 cosi': ogni
// turno ha una versione sola, la 1, senza date. Quello che un turno e' in un giorno lo dice Planner::version_on (turni.hpp), mai questo file.

#include "domain_models.hpp"
#include "schemi_dati.hpp"

namespace kzero::api::turni {

inline constexpr const char* kFile = "turni.json";
inline constexpr int kVersione = 2;

const char* nome_giorno(int g);   // 0 = lunedi
JsonDati giorni_json(const kzero::Weekdays& w);
JsonDati elemento_json(const kzero::ShiftItem& i);
// Il contenuto di una versione (senza numero, periodi e storia): per vedere se due sono uguali e quali cose cambiano.
JsonDati contenuto_json(const kzero::ShiftVersion& v);
JsonDati turno_json(const kzero::Shift& s);
// turni.json, con i turni nell'ordine in cui stanno.
JsonDati documento(const kzero::Package& p);

}  // namespace kzero::api::turni
