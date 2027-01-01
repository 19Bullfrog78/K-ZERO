#pragma once
// K-Zero API - la corsa annullata che torna (K-048). Una regola sola per togli-interruzione, chiudi-interruzione --al e correggi-interruzione: ogni corsa e ogni giorno LIBERO torna subito;
// un giorno in cui rimetterla farebbe nascere un errore nei dati (il suo posto e' occupato) resta annullato, scritto nel registro "da riorganizzare" (K-CTR-260) finche' una persona
// non libera il posto. Niente torna da solo, e niente di libero resta fermo. L'errore grave e' la corsa segnata "non si fa" che poi si fa (REGOLE.md).

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "lettore.hpp"
#include "linee.hpp"
#include "turni.hpp"
#include "vista.hpp"

namespace kzero::api::ritorni {

struct Giro {   // una corsa di linea, un giorno
    kzero::Code corsa, elemento;   // CL-000001, C-CL-000001
    kzero::Day giorno = 0;
    kzero::Minutes ora = 0;
};
struct Trattenuta {
    Giro giro;
    std::vector<kzero::Problem> errori;   // quelli che nascerebbero rimettendola
};
struct Esito {
    kzero::LineRegister registro;          // quello voluto, con i giorni trattenuti
    std::vector<Giro> tornate;             // nel periodo del pacchetto
    std::vector<Trattenuta> trattenute;    // in ordine di giorno, ora e codice: con l'allarme
    std::vector<Trattenuta> passate;       // giorni prima di --data che non possono tornare: restano annullati com'erano, senza allarme
};
// Dal registro di prima a quello voluto dal comando: che cosa torna e che cosa no. comando: --data e il riferimento, per l'allarme.
Esito rimetti(const Lettura& vecchia, const kzero::LineRegister& dopo, const kzero::LineMark& comando);

// Le corse da riorganizzare che adesso si potrebbero rimettere: quelle che un comando dei turni ha liberato.
std::vector<Giro> liberate(const Lettura& prima, const Lettura& dopo);

// Per l'uscita: prima gli allarmi, uno per corsa, con tutti i suoi giorni; poi una lista di passi sola per tutto il comando, dove ogni azione c'e' una volta. Fatti i passi come sono scritti
// (liberare il posto, oppure dare la corsa a un altro turno) e ripetuto il comando, la corsa gira in tutti i giorni.
struct Pezzo {                             // il codice e l'ora che la corsa ha in quei giorni: cambiano con la versione e con una deviazione
    kzero::Code elemento;
    kzero::Minutes ora = 0;
    std::set<kzero::Day> giorni;
    std::string quando;
};
struct Parte {
    std::set<kzero::Day> giorni;
    std::string quando;
    std::vector<std::string> perche;
};
struct Allarme {
    kzero::Code corsa;
    std::string nome;
    std::set<kzero::Day> giorni;
    std::string quando;                    // gli stessi giorni a parole, mai tagliati: "dal 2027-02-08 al 2027-03-26 (34 giornate)" se in mezzo ci sono tutti quelli in cui la corsa girerebbe
    std::vector<Pezzo> elementi;
    std::optional<Parte> ferma, tornata;   // resta ferma perche' il posto e' occupato; tornata, ma nessuno la fa
};
struct DaFare {
    std::vector<Allarme> allarmi;
    std::vector<std::string> passi;
    std::vector<Allarme> passate;          // i giorni gia' passati che restano annullati, con chi teneva il posto (solo "ferma")
    bool per_un_cambio = false;            // K-049: non e' una corsa che torna, e' una linea che cambia ("tornata" dice perche' nessuno la fa)
};
DaFare da_fare(const Esito& e, const Lettura& nuova, kzero::Day data, const Visibilita& vista);
// K-049: le corse di quelle linee (CL-000001) che dopo un cambio si devono fare e nessuno fa, da --data in poi. Non quelle che anche prima, quel giorno, non faceva nessuno.
DaFare nessuno_le_fa(const Lettura& prima, const Lettura& dopo, const std::set<kzero::Code>& linee, kzero::Day data, const Visibilita& vista);
Json allarmi_json(const DaFare& d);        // senza i passi
Json passate_json(const DaFare& d);
std::string allarmi_testo(const DaFare& d);   // "ATTENZIONE: la corsa ... SI DEVE FARE e nessuno la fa", i giorni, chi la tiene ferma; poi "COME FARE", i passi
std::string passate_testo(const DaFare& d);

std::string giorni_testo(const std::set<kzero::Day>& g);   // "il 2027-02-03, dal 2027-02-08 al 2027-02-12": mai tagliato

}  // namespace kzero::api::ritorni
