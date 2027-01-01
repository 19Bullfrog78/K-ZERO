#pragma once
// K-Zero API - i preavvisi (K-048, punto 3): il documento che si scrive, e come si dicono accanto a una corsa. La stessa forma per ogni corsa: mai il tipo di servizio (K-017), mai
// niente che faccia credere che la corsa non si fa: chi la fa si presenta comunque.

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "lettore.hpp"
#include "preavvisi.hpp"
#include "turni.hpp"
#include "vista.hpp"

namespace kzero::api::preavvisi {

constexpr const char* kFile = "preavvisi.json";

// Le righe sull'ingresso: "motivo", e correggendo anche "dal" e "al". Scritte male: K-ERR-050, con la riga e il campo, mai il valore.
struct Valori {
    std::optional<kzero::Day> dal, al;
    std::optional<std::string> motivo;
};
Valori leggi(const std::vector<std::string>& righe, bool con_date);

JsonDati documento(const kzero::NoticeRegister& r);

// Accanto alla corsa: [{numero, motivo}]; vuoto se non ce n'e'. Il testo: "POTREBBE NON FARSI (neve): presentarsi comunque".
Json della_corsa(const std::vector<const kzero::TripNotice*>& v);
std::string della_corsa_testo(const Json& v);
// In testa al turno: le corse vere di quel giorno che ne hanno. Una corsa annullata no: vale NON SI FA.
Json del_turno(const kzero::ShiftDay& sd, const kzero::TripNotices& n);
std::vector<std::string> del_turno_testo(const Json& v);

// Le corse, le schede, le linee o i lotti che un comando toglierebbe e che un preavviso nomina: finche' c'e' non si tolgono, se no il preavviso si perderebbe in silenzio. Vuoto: nessuno; se no
// una frase con un comando solo, pronto: "CL-000001 e' nei preavvisi 3, 5 (corse che potrebbero non farsi): prima kzero togli-preavviso --numeri "3;5"".
std::string chi_nomina(const kzero::Package& p, const std::set<kzero::Code>& codici);

}  // namespace kzero::api::preavvisi
