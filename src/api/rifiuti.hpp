#pragma once
// K-Zero API - (K-046, D1) una regola sola per i messaggi di un rifiuto, in anteprima e con --scrivi: un dato protetto che sta nella cassaforte si dice
// solo a chi ha chiesto di vedere la sua classe (--includi-dati-*); agli altri la frase senza il dato, con l'opzione e il comando per vederlo. Quello
// che l'utente ha scritto nell'ingresso dello stesso comando si puo' dire: non svela niente. Un rifiuto dopo l'apertura della cassaforte lascia sempre la
// sua voce nel registro degli accessi (accesso::cambia, accesso::apri), quindi quello che si vede sta nel registro.
// Un rifiuto dice comunque che il comando non si puo' fare: a volte basta a capire qualcosa (es. "niente cambia"); per questo c'e' la voce.

#include <string>

#include "schemi_dati.hpp"

namespace kzero::api {

// Personale; particolare (salute); legato = personale di chi va in un luogo sensibile, che vuole tutte e due le opzioni.
enum class Protetto { Personale, Particolare, Legato };

inline bool si_vede(const Visibilita& v, Protetto p) {
    return (p == Protetto::Particolare || v.personali) && (p == Protetto::Personale || v.particolari);
}
// La coda della frase senza il dato: " (<cosa> e' un dato particolare: si vede con --includi-dati-particolari, qui o in <dove>)". dove: il comando che
// lo mostra; vuoto: solo qui. qui = falso: questo comando non ha l'opzione (senza un altro comando da dire: " (<cosa> e' un dato particolare, che
// questo comando non mostra)").
inline std::string non_mostrato(Protetto p, const std::string& cosa, const std::string& dove = std::string(), bool qui = true) {
    const std::string opzioni = p == Protetto::Personale     ? "--includi-dati-personali"
                                : p == Protetto::Particolare ? "--includi-dati-particolari"
                                                             : "--includi-dati-personali e --includi-dati-particolari";
    const std::string che = " (" + cosa + " e' un dato " + (p == Protetto::Particolare ? "particolare" : "personale");
    if (dove.empty() && !qui) return che + ", che questo comando non mostra)";
    return che + ": si vede con " + opzioni + (dove.empty() ? "" : qui ? ", qui o in " + dove : ", in " + dove) + ")";
}

}  // namespace kzero::api
