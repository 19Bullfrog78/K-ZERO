#pragma once
// K-Zero API - cosa ristampare e chi avvisare (K-048, punto 4). Un foglio stampato e' fermo a quando e' stato stampato, e puo' essere l'unica cosa che l'autista vede: ogni comando
// che cambia i turni di un giorno (linee, interruzioni, date, preavvisi, turni) dice in fondo quali fogli non valgono piu' e chi fa quei turni. Il programma non avvisa nessuno, e
// nessun testo deve farlo credere. I giorni prima di --data non si ristampano. Una funzione sola per tutti i comandi.

#include <set>
#include <string>
#include <vector>

#include "lettore.hpp"
#include "vista.hpp"

namespace kzero::api::ristampa {

struct Foglio {   // un turno, i giorni in cui e' diverso
    kzero::Code turno;
    std::set<kzero::Day> giorni, tutti;   // tutti: quelli in cui il turno c'e' (prima o dopo), per dirli a periodi
    bool non_c_e_piu = false;             // in quei giorni il turno non c'e' piu'
    std::set<kzero::Code> altrove;        // K-049, con un comando delle linee: le corse di linea che aveva quei giorni e che si fanno lo stesso, ma non in questo turno
};
struct Chi {      // chi fa quei turni; persona vuota: il turno e' scoperto. Le persone non note a chi chiede non si dicono: "chi fa il turno T-..."
    kzero::Code turno, persona;
    std::string nome;
    std::set<kzero::Day> giorni, tutti;
};
struct Torna {    // una corsa annullata che si fa di nuovo, con quello che dice un foglio gia' stampato
    kzero::Code corsa, elemento;
    std::string nome;
    kzero::Minutes ora = 0;
    std::set<kzero::Day> giorni, tutti;
    std::vector<std::string> nei_turni;
};
struct Esito {
    std::vector<Foglio> fogli;
    std::vector<Chi> chi;
    std::vector<Torna> tornano;
};
// data: --data del comando. Due pacchetti gia' letti, prima e dopo.
Esito cosa_cambia(const Lettura& prima, const Lettura& dopo, kzero::Day data);

void nel_json(Json& j, const Esito& e, const Visibilita& vista);   // "da_ristampare" e "da_avvisare"
Json tornano_json(const Esito& e);
std::string tornano_testo(const Esito& e);                         // per prima cosa nell'uscita (mai tagliato)
std::string in_fondo(const Esito& e, const Visibilita& vista);     // "DA RISTAMPARE ... DA AVVISARE (K-Zero non lo fa) ..."

}  // namespace kzero::api::ristampa
