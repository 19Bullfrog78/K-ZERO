#pragma once
// K-Zero API - quello che qualcuno ha scritto a mano in un calendario fatto dal registro delle linee (K-046, D3; K-047, punto 0). Un comando che riscrive quel
// calendario guarda giorno per giorno, contro la regola del registro (kzero::LineDays), e per ogni giorno scritto a mano:
// - resta nel file com'era, e lo si dice, se il comando non lo riguarda: per interrompi-corse e aggiungi-date-corsa (che servono proprio a portarne uno alla volta
//   nel registro) se il registro di quel giorno dice le stesse cose di prima; per ogni comando se la corsa non aveva e non ha una versione che lo faccia girare;
// - non e' perso, e lo si dice, se l'ha deciso il comando: adesso quel giorno non ha piu' una versione, o e' dentro l'interruzione che si scrive, o non e' piu' suo;
// - se no, se dopo il comando la corsa farebbe altro da quello che dice il file, ci si ferma, con i passi per scriverlo nel registro.
// I messaggi dicono sempre se quel giorno la corsa gira o no.

#include <map>
#include <set>
#include <string>
#include <vector>

#include "lettore.hpp"
#include "linee_scrittura.hpp"

namespace kzero::api::linee {

struct ComandoAMano {
    bool tiene = false;               // interrompi-corse, aggiungi-date-corsa: i giorni che non riguardano il comando restano nel file com'erano
    int corregge = 0;                 // la deviazione che il comando corregge, chiude o riapre (0: nessuna): i passi comprendono gia' il periodo che chiede
    std::vector<std::string> cosa;    // quali valori cambia
};

// I calendari da scrivere al posto di quelli del registro, con quello che resta scritto a mano. dopo: il pacchetto con i calendari del registro.
// Vuoto: niente da tenere.
std::map<kzero::Code, JsonDati> da_tenere(const Lettura& vecchia, const Lettura& dopo, const ComandoAMano& comando);

struct AMano {
    std::vector<std::string> informazioni;
    std::string rifiuto;              // vuoto: niente si perde
};
// nuova: il pacchetto come lo scrive il comando (con da_tenere).
AMano scritto_a_mano(const Lettura& vecchia, const Lettura& nuova, const ComandoAMano& comando);

// I giorni in cui, secondo i calendari scritti nei file, la corsa gira due volte (K-CTR-251), e i calendari diversi dal registro.
struct DueVolte {
    std::vector<kzero::Day> giorni;
    std::vector<kzero::Code> calendari;
};
DueVolte due_volte(const kzero::LineTrip& corsa, const kzero::Index& idx, const std::set<kzero::Code>& diversi);

}  // namespace kzero::api::linee
