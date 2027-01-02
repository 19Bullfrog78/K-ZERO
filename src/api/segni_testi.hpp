#pragma once
// K-Zero API - come si dice il segno sul turno (K-049, punto 3): in cima al turno e accanto alla corsa, in kzero giornata e kzero turni --data. Il documento JSON prima, il testo da quello.
// Le corse annullate vengono prima (annullate_testi.hpp). Mai niente che faccia credere che qualcuno e' stato avvisato: il programma non avvisa nessuno.

#include <functional>
#include <string>
#include <vector>

#include "segni_corse.hpp"
#include "turni.hpp"
#include "vista.hpp"

namespace kzero::api::segni {

inline constexpr int kGiorni = 14;   // per quanti giorni si segna un orario o un percorso nuovo, se l'azienda non l'ha scritto (aziende.json, giorni_segno_cambio)

using Luogo = std::function<Json(const kzero::Code&)>;   // {codice, nome}, con il filtro dell'uscita

// Accanto alla corsa: null se non ha un segno.
Json della_corsa(const kzero::PlannedItem& i, const kzero::ShiftDay& sd, const kzero::TripSigns& segni, const kzero::Index& idx, const Luogo& luogo);
std::string della_corsa_testo(const Json& c);   // "DEVIATA fino al 2027-02-19 (Lavori): non passa da Castelrovo alto (F-CASTELROVO-ALTO)"
// In cima al turno: {turno_cambiato, corse}; null se non c'e' niente. Una corsa che non si fa (annullata con la conferma) no: lo dice accanto a lei.
Json del_turno(const kzero::ShiftDay& sd, const kzero::Planner& piano, const kzero::TripSigns& segni, const Luogo& luogo);
std::vector<std::string> del_turno_testo(const Json& t);

}  // namespace kzero::api::segni
