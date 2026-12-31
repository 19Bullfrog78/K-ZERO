#pragma once
// K-Zero API - la corsa annullata che torna (K-048). Una regola sola per togli-interruzione, chiudi-interruzione --al e correggi-interruzione: ogni corsa e ogni giorno LIBERO torna subito;
// un giorno in cui rimetterla farebbe nascere un errore nei dati (il suo posto e' occupato) resta annullato, scritto nel registro "da riorganizzare" (K-CTR-260) finche' una persona
// non libera il posto. Niente torna da solo, e niente di libero resta fermo. L'errore grave e' la corsa segnata "non si fa" che poi si fa (REGOLE.md).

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
    std::vector<Trattenuta> trattenute;    // in ordine di giorno, ora e codice
};
// Dal registro di prima a quello voluto dal comando: che cosa torna e che cosa no. comando: --data e il riferimento, per l'allarme.
Esito rimetti(const Lettura& vecchia, const kzero::LineRegister& dopo, const kzero::LineMark& comando);

// Le corse da riorganizzare che adesso si potrebbero rimettere: quelle che un comando dei turni ha liberato.
std::vector<Giro> liberate(const Lettura& prima, const Lettura& dopo);

// Per l'uscita: chi tiene ferma la corsa e i passi, in ordine; oppure perche' una corsa tornata non la fa nessuno.
struct Allarme {
    kzero::Code corsa, elemento;
    std::string nome;
    kzero::Minutes ora = 0;
    std::set<kzero::Day> giorni;
    std::string quando;                    // gli stessi giorni a parole, mai tagliati: "dal 2027-02-08 al 2027-03-26 (34 giornate)" se in mezzo ci sono tutti quelli in cui la corsa girerebbe
    bool tornata = false;                  // la corsa e' tornata, ma nessuno la fa
    std::vector<std::string> perche, passi;
};
std::vector<Allarme> allarmi(const Esito& e, const Lettura& nuova, kzero::Day data, const Visibilita& vista);
Json allarme_json(const Allarme& a);
std::string allarme_testo(const Allarme& a);   // "ATTENZIONE: la corsa ... SI DEVE FARE e nessuno la fa", i giorni, chi la tiene ferma, i passi

std::string giorni_testo(const std::set<kzero::Day>& g);   // "il 2027-02-03, dal 2027-02-08 al 2027-02-12": mai tagliato

}  // namespace kzero::api::ritorni
