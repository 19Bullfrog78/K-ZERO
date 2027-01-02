#pragma once
// K-Zero API - le strade dei rifiuti quando i turni seguono le linee (K-049): che cosa scrivere, con il comando o la riga pronta. Una strada si da' solo se si puo' fare davvero, fino in
// fondo: le prove (tests/test_strade.cpp) la eseguono come e' scritta. I comandi sui turni li fa turno_giorni::cambia.

#include <set>
#include <string>
#include <vector>

#include "lettore.hpp"
#include "turni_seguono.hpp"
#include "vista.hpp"

namespace kzero::api::strade {

// Un errore nato dai turni: l'assegnazione del singolo giorno, se viene da li'; le attivita' da togliere a chi non la fa e ne ha ancora; il turno che non la fa. Solo per gli errori che chi
// lancia il comando puo' vedere: di uno riservato non si dice nemmeno di quale turno e' (K-014). in_coda: dopo un'altra strada ("; oppure ...").
std::string dei_turni(const std::vector<kzero::Problem>& tutti, const Lettura& nuova, const seguono::Esito& e, const Visibilita& vista, bool in_coda = false);

// Il mezzo non e' dove deve (K-CTR-256): le righe del viaggio, da completare con le ore e i km veri.
std::string righe_del_viaggio(const std::vector<kzero::Problem>& salti);
// Il salto al capo di un turno: in quei giorni il turno comincia, o finisce, da un'altra parte. Il comando pronto per scriverlo, da fare prima di ripetere questo; vuoto: nessun salto e' a un
// capo (dentro il turno, o dove il mezzo passa da un turno all'altro, il posto scritto nel turno non c'entra).
std::string dei_capi(const std::vector<kzero::Problem>& salti, const Lettura& vecchia, const kzero::LineRegister& nuovo, const seguono::Esito& e);

// Il cambio non finisce: la corsa di prima e quella nuova valgono tutte e due senza una fine (l'ultima versione, o una deviazione aperta).
bool senza_fine(const kzero::LineRegister& vecchio, const kzero::Code& prima, const kzero::LineRegister& nuovo, const kzero::Code& corsa);
// Dopo il comando sul turno si ripete questo: "com'e'", "senza la riga 3". tolte: le righe che non servono piu'. Le versioni di quei turni avranno un numero nuovo: una riga che ne nomina una
// non varrebbe piu'.
std::string come_si_ripete(const seguono::Divise& righe, const std::set<kzero::Code>& turni, const std::set<int>& tolte);

}  // namespace kzero::api::strade
