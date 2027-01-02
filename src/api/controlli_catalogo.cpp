// K-Zero API - catalogo dei controlli e testo dei messaggi (vedi controlli_catalogo.hpp e docs/controlli.md).
#include "controlli_catalogo.hpp"

#include <algorithm>
#include <cmath>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "pacchetto.hpp"
#include "riservatezza.hpp"
#include "tempo.hpp"
#include "vista.hpp"

namespace kzero::api {

using kzero::Check;

namespace {

// --- Orari di lavoro (K-011) -----------------------------------------------------------------------------------------
// I messaggi delle violazioni si compongono da pezzi: chi, cosa (per variante), quando. Gli avvisi "da confermare" finiscono
// con {motivi} (Param::Kind::Reasons): ". E' un avviso perche' ...", vuoto per gli errori.

struct Pezzo {
    std::string cosa;
    std::string quando = "{giorni}";
};

// {giorni:forma}: i giorni di inizio di settimane, mesi o periodi mobili (Presentatore, testo_inizi).
const std::string kSettimana = "{giorni:settimane}";
const std::string kDueSettimane = "{giorni:due_settimane}";
const std::string kMese = "{giorni:mesi}";
const std::string kPeriodi = "{giorni:periodi}";

std::vector<std::string> componi(const std::string& testa, const std::vector<Pezzo>& pezzi, const std::string& coda) {
    std::vector<std::string> v;
    for (const Pezzo& p : pezzi) v.push_back(testa + p.cosa + ", " + p.quando + coda + ".");
    return v;
}

std::map<int, std::string> componi_personali(const std::string& testo, const std::vector<Pezzo>& pezzi, const std::string& coda) {
    std::map<int, std::string> m;
    for (std::size_t i = 0; i < pezzi.size(); ++i) m[static_cast<int>(i)] = testo + ", " + pezzi[i].quando + coda + ".";
    return m;
}

const std::vector<Pezzo> kLavoro = {
    {"{misura} della giornata {misurato}, massimo {limite}"},
    {"{misura} nelle 24 ore dall'inizio della giornata {misurato}, massimo {limite}"},
    {"{misura} della settimana {misurato}, massimo {limite}", kSettimana},
    {"{misura} del mese {misurato}, massimo {limite}", kMese},
    {"media alla settimana del {misura} su {periodo} settimane {misurato}, massimo {limite}", kPeriodi},
    {"lavoro di fila senza una pausa di almeno {frazione}: {misurato}, massimo {limite}"},
    {"pause della giornata (in parti di almeno {frazione}) {misurato}, ma con {lavoro} di lavoro ne servono {limite}"},
    {"con lavoro notturno (dalle {notte_dalle} alle {notte_alle}) il lavoro nelle 24 ore e' {misurato}, massimo {limite}"},
    {"{misurato} giornate di lavoro in {anni} anni, massimo {limite}"},
    {"ampiezza della giornata (dalla prima all'ultima attivita') {misurato}, massimo {limite}"},
    {"{misurato} giorni di lavoro di fila, massimo {limite}"},
    {"media alla settimana del {misura} su {periodo} mesi {misurato}, massimo {limite}", kPeriodi},
    {"media alla settimana del {misura} su {periodo} giorni {misurato}, massimo {limite}", kPeriodi},
};

const std::vector<Pezzo> kGuida = {
    {"guida di fila {misurato} dalle {dalle} senza l'interruzione che azzera il conto, massimo {limite}"},
    {"guida tra due riposi giornalieri {misurato}, oltre il massimo con l'estensione di {limite}"},
    {"guida tra due riposi giornalieri {misurato}, oltre {limite}: e' l'estensione numero {volte} della settimana, ne sono "
     "ammesse {volte_massime}"},
    {"guida della giornata {misurato}, massimo {limite}"},
    {"guida della settimana {misurato}, massimo {limite}", kSettimana},
    {"guida in due settimane consecutive {misurato}, massimo {limite}", kDueSettimane},
    {"guida del mese {misurato}, massimo {limite}", kMese},
};

const std::vector<Pezzo> kRiposoGiornaliero = {
    {"nelle 24 ore dall'inizio della giornata il riposo piu' lungo e' {misurato}, minimo {limite}"},
    {"nelle 24 ore dalle {dalle} (fine del riposo precedente) nessun riposo di almeno {limite}: il piu' lungo e' {misurato}"},
    {"{misurato} riposi giornalieri ridotti tra due riposi settimanali (questo di {riposo}), ne sono ammessi {limite}"},
    {"media del riposo giornaliero su {periodo} giorni {misurato}, minimo {limite}", kPeriodi},
    {"riposo tra la giornata prima e questa {misurato}, minimo {limite}"},
};

const std::vector<Pezzo> kRiposoSettimanale = {
    {"nessun riposo settimanale di almeno {limite} (il riposo piu' lungo e' {misurato})", kSettimana},
    {"nessun riposo settimanale regolare di almeno {limite} in due settimane consecutive (il riposo piu' lungo e' {misurato})",
     kDueSettimane},
    {"il riposo settimanale comincia {misurato} dopo la fine del precedente, oltre {limite} periodi di 24 ore",
     "dalla fine del riposo settimanale {giorni}"},
    {"la riduzione del riposo settimanale ({misurato} in meno) non e' compensata entro la fine della settimana numero {limite} dopo, "
     "attaccata a un riposo",
     kSettimana},
    {"il riposo della settimana e' coperto da un riposo lungo di una settimana accanto (cumulo, minimo {limite} per settimana): "
     "va confermato che il cumulo sia ammesso",
     kSettimana},
};

const std::vector<Pezzo> kContratto = {
    {"lavoro contato nella giornata {misurato}, massimo {limite}"},
    {"lavoro contato nella settimana {misurato}, massimo {limite}", kSettimana},
    {"lavoro contato nel mese {misurato}, massimo {limite}", kMese},
};

const std::vector<Pezzo> kScelte = {
    {"lavoro della giornata {misurato}, massimo {limite}"},
    {"lavoro della settimana {misurato}, massimo {limite}", kSettimana},
    {"lavoro del mese {misurato}, massimo {limite}", kMese},
    {"guida della giornata {misurato}, massimo {limite}"},
    {"guida della settimana {misurato}, massimo {limite}", kSettimana},
    {"ampiezza della giornata (dalla prima all'ultima attivita') {misurato}, massimo {limite}"},
    {"riposo prima della giornata {misurato}, minimo {limite}"},
    {"{misurato} giorni di lavoro di fila, massimo {limite}"},
};

std::vector<Pezzo> straordinario(const std::string& quando) {
    return {{"{misurato} di {misura}, oltre il normale di {normale} (massimo {limite}) della regola {regola} ({fonte})", quando + ": {obbligo}"},
            {"{misurato} di {misura}, oltre il normale di {normale} (massimo {limite}) della regola {regola} ({fonte})",
             quando + ", in un turno ricorrente: {obbligo}"},
            {"{misurato} di {misura}, oltre il normale di {normale} (massimo {limite}) della regola {regola} ({fonte})",
             quando + ", in un turno ricorrente con le speciali esigenze dell'azienda ({riferimento}): {obbligo}"}};
}

// --- Testi comuni (K-018, testi_liberi.hpp) ----------------------------------------------------------------------------
// {testo} e' il testo comune (lo vede chiunque); {dove} il campo come nella tabella di docs/controlli.md e il codice
// dell'elemento, cioe' quello che serve per scrivere un falso allarme; {persona} e {parola} sono dati personali (di base
// "una persona o una casa dei dati" e "una parola"). Ultima variante di ogni controllo: un falso allarme che non spegne piu'
// niente (pacchetto.json, falsi_allarmi), con la riservatezza del suo controllo.
void aggiungi_testi_liberi(std::vector<DefinizioneControllo>& c) {
    const Livello A = Livello::Avviso;
    const Classe N = Classe::Comune, PE = Classe::Personale, PA = Classe::Particolare;
    const std::string rimedio_nome =
        " Il testo e' un dato comune: lo vede chiunque, anche senza permessi e senza la cassaforte. Scriverlo senza il nome; se e' un "
        "caso (es. una via con lo stesso nome), scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi).";
    const std::string legato = ", che e' legato a un luogo sensibile (il suo nome si vede solo con i dati personali e particolari "
                               "insieme)";
    const std::string inutile =
        "Il falso allarme del {quando} sul testo \"{testo}\" ({dove}, {file}) non spegne piu' niente: ";
    const std::string togli = " Toglierlo, oppure correggere il campo, l'elemento o il testo.";
    c.push_back({Check::NameInCommonText, "K-CTR-136", A, PE, "Nome di una persona o di una casa in un testo comune",
                 {"Il testo \"{testo}\" ({dove}) contiene il nome intero {persona}." + rimedio_nome,
                  "Il testo \"{testo}\" ({dove}) e' un testo delle cose {persona} e contiene una parola del suo nome {parola}." +
                      rimedio_nome,
                  "Il testo \"{testo}\" ({dove}) contiene il nome intero {persona}" + legato + "." + rimedio_nome,
                  "Il testo \"{testo}\" ({dove}) e' un testo delle cose {persona}" + legato + ", e contiene una parola del suo nome "
                  "{parola}." + rimedio_nome,
                  inutile + "il testo non contiene piu' il nome di nessuna persona o casa dei dati (o non c'e' piu' un testo uguale "
                            "in quel campo)." + togli},
                 {{2, PA}, {3, PA}}});
    c.push_back({Check::HealthWordInCommonText, "K-CTR-137", A, N, "Parola sulla salute in un testo comune",
                 {"Il testo \"{testo}\" ({dove}) contiene parole sulla salute ({parole}): lascia capire un dato sulla salute ed e' un dato comune, che vede "
                  "chiunque. Scriverlo senza quelle parole (il tipo di servizio e di gruppo va nel suo campo, che e' riservato); se non "
                  "parla di salute, scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi).",
                  inutile + "il testo non contiene piu' nessuna parola sulla salute degli elenchi (o non c'e' piu' un testo uguale in "
                            "quel campo)." + togli}});
    c.push_back({Check::PlaceMaybeSensitive, "K-CTR-138", A, N, "Luogo con una parola sulla salute nel nome, non segnato sensibile",
                 {"Il luogo {luogo} ha nel nome \"{testo}\" ({dove}) parole sulla salute ({parole}), ma non e' segnato sensibile: forse e' un luogo sensibile (es. un "
                  "centro diurno o di terapia), dove chi ci va lascia capire un dato sulla salute. Se lo e', segnarlo (\"sensibile\": "
                  "true); se no, scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi).",
                  "Il luogo {luogo} ha nel nome \"{testo}\" ({dove}) parole sulla salute ({parole}): forse e' un luogo sensibile (es. un centro diurno o di terapia), "
                  "ma luoghi.json e' della versione 1, che non puo' segnare i luoghi sensibili. Se lo e', passare alla versione 2 e "
                  "segnarlo (\"sensibile\": true); se no, scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi).",
                  inutile + "il nome non contiene piu' nessuna parola sulla salute degli elenchi, oppure il luogo e' segnato sensibile "
                            "(o non c'e' piu' un nome uguale in quel campo)." + togli}});
}

// K-021: le schede dei servizi. Sulle schede lette (kzero leggi-schede) e sul registro (anche kzero controlla). Nessun messaggio
// riporta il valore di una cella: foglio, riga, colonna e il Nr della scheda (dato comune).
void aggiungi_schede(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PA = Classe::Particolare;
    const std::string dove = "Scheda {scheda} (foglio \"{foglio}\", riga {riga}, colonna \"{colonna}\"): ";
    const std::string ferma = ": la scheda si ferma (le altre del file vanno avanti). Correggere la copia e rileggere il file.";
    c.push_back({Check::CardUnreadable, "K-CTR-160", E, N, "Scheda dei servizi che non si legge",
                 {dove + "la cella ha un errore di Excel o e' troppo lunga" + ferma,
                  dove + "la cella e' vuota, e serve" + ferma,
                  dove + "lo stesso Nr e' su piu' righe del foglio delle schede: non si sa quale sia" + ferma,
                  dove + "lo stesso ID e' su piu' schede del file: due schede con lo stesso ID non si leggono insieme" + ferma,
                  dove + "verso e momento non sono uno dei testi del profilo" + ferma,
                  dove + "una scuola non e' una scuola del pacchetto (nessuna ha questo codice esterno del profilo)" + ferma +
                      " Se la scuola c'e', aggiungerle il codice esterno (scuole.json).",
                  dove + "una scuola vale per piu' scuole del pacchetto (stesso codice esterno)" + ferma,
                  dove + "la data e' scritta male o non esiste" + ferma,
                  dove + "la disattivazione e' prima dell'attivazione" + ferma,
                  dove + "la casella ha una parola che non e' un segno del profilo (vuota = non segnata)" + ferma,
                  dove + "la cadenza segna i giorni, ma nessun giorno ha la X" + ferma,
                  dove + "il numero e' scritto male" + ferma,
                  dove + "l'orario e' scritto male o non esiste" + ferma,
                  dove + "il calendario non e' un calendario del pacchetto (nessuno ha questo codice esterno del profilo)" + ferma +
                      " Se c'e', aggiungergli il codice esterno (calendari.json).",
                  dove + "il calendario vale per piu' calendari del pacchetto (stesso codice esterno)" + ferma,
                  dove + "la cadenza non e' una delle cadenze del profilo (il programma non la tratta come un'altra)" + ferma,
                  dove + "la parola di scheda nuova o modifica non e' una di quelle del profilo" + ferma,
                  dove + "il punto di raccolta non e' un luogo del pacchetto (ne' una scuola, ne' un codice esterno, ne' un nome)" + ferma +
                      " Aggiungere il codice esterno o il nome alternativo al luogo (luoghi.json).",
                  dove + "il punto di raccolta vale per piu' luoghi del pacchetto" + ferma + " Scrivere il codice esterno del luogo.",
                  dove + "nella riga ci sono sia il punto di raccolta sia la casa, o nessuno dei due: uno solo" + ferma,
                  dove + "il codice della casa non e' una casa porta a porta (e' un luogo pubblico, un ricovero, o non e' un codice)" +
                      ferma + " Una casa si scrive con un codice di luogo privato porta a porta, mai con l'indirizzo.",
                  dove + "il punto di raccolta contiene la parola dell'accompagnatore: va nella sua colonna (sale o scende), e il punto "
                         "si scrive senza" + ferma,
                  dove + "la parola dell'accompagnatore non e' una di quelle del profilo per \"sale\" o \"scende\"" + ferma,
                  dove + "l'accompagnatore sale (o scende) in una riga che non ha nessuno che sale (o scende): i numeri lo comprendono" +
                      ferma,
                  dove + "l'accompagnatore scende prima di essere salito, o sale quando e' gia' a bordo" + ferma,
                  dove + "alla fine l'accompagnatore e' ancora a bordo: manca la riga dove scende" + ferma,
                  dove + "l'orario e' prima di quello della riga prima" + ferma,
                  dove + "scendono piu' persone di quelle a bordo" + ferma,
                  dove + "la somma di St. Car. non e' uguale a Totali alunni" + ferma,
                  dove + "la somma di St. Scar. non e' uguale a Totali alunni" + ferma,
                  dove + "la somma dei km pieni non e' uguale a Tot Km Carico" + ferma,
                  dove + "la somma dei km vuoti non e' uguale a Tot Km Vuoto" + ferma,
                  dove + "una scuola della scheda non ha la sua riga tra le fermate" + ferma +
                      " Se chi viaggia passasse su un altro mezzo (coincidenza, K-023), la scheda dovrebbe avere una scuola sola e l'ultima "
                      "riga (andata) o la prima (ritorno) dovrebbe essere un punto di trasbordo autorizzato, con qualcuno che scende (o sale) "
                      "li'.",
                  dove + "il punto di raccolta e' una scuola che non e' tra le scuole della scheda" + ferma,
                  dove + "la data e' fuori dal periodo della scheda (attivazione, disattivazione)" + ferma,
                  dove + "la cadenza vuole le date una per una, e il foglio delle date non ne ha" + ferma,
                  dove + "la scheda ha meno di due righe tra le fermate" + ferma,
                  dove + "due righe di fila nello stesso luogo alla stessa ora sono un passaggio solo: la seconda non puo' avere km" + ferma,
                  dove + "la data scelta (validita') e' prima dell'attivazione" + ferma,
                  dove + "la data scelta (validita') e' dopo la disattivazione: la scheda non varrebbe nessun giorno" + ferma,
                  dove + "lo stesso ID e' gia' nel registro con un altro contratto o un altro committente: mai unito" + ferma,
                  dove + "l'accompagnatore sale e scende nello stesso passaggio (due righe di fila nello stesso luogo alla stessa ora)" +
                      ferma,
                  dove + "la riga ha una casa, ma il pacchetto e' di livello \"solo numeri\": le case stanno solo nel livello completo" +
                      ferma,
                  // K-023: le interruzioni.
                  dove + "l'interruzione finisce prima di cominciare (Al prima di Dal)" + ferma,
                  dove + "l'interruzione esce dal periodo della scheda (attivazione, disattivazione): forse un anno scritto male" + ferma,
                  dove + "l'interruzione si sovrappone a un'altra della stessa scheda (anche due righe uguali): il programma non sceglie "
                         "quale e' giusta" + ferma,
                  dove + "l'interruzione contiene una data elencata della scheda: per quel giorno la scheda direbbe due cose opposte" +
                      ferma,
                  dove + "la versione nuova non avrebbe nessun giorno di servizio (calendario della scheda, interruzioni comprese, dalla "
                         "data da cui varrebbe), oppure la versione di prima, accorciata al giorno prima, resterebbe senza giorni: la scheda "
                         "si ferma e niente e' scritto (le altre del file vanno avanti). Scegliere un'altra data (--validita-scheda), o "
                         "togliere prima la versione di prima (kzero togli-scheda).",
                  // K-024: il tipo per scheda e il numero dei disabili (dati particolari: senza il permesso si contano soltanto).
                  dove + "le regole del tipo {regole} del profilo scattano tutte su questa scheda e danno tipi diversi: il programma non "
                         "sceglie quale vale" + ferma + " Se la copia e' giusta, correggere le regole del profilo (profili_schede.json).",
                  dove + "il numero dei disabili e' scritto male (un numero intero da 0 in su; la cella vuota vuol dire \"non scritto\")" + ferma,
                  dove + "i disabili sono piu' delle persone a bordo (Totali alunni, accompagnatore escluso)" + ferma,
                  // K-029: l'ID di una scheda del committente uguale al codice di una scheda della ditta.
                  dove + "l'ID e' il codice di una scheda della ditta: non si saprebbe di quale scheda si parla nei punti e nei giri" + ferma},
                 {{48, PA}, {49, PA}, {50, PA}}});
    c.push_back({Check::CardRowWithoutCard, "K-CTR-161", E, N, "Riga senza la sua scheda",
                 {"Foglio \"{foglio}\", riga {riga}: il Nr e' vuoto o non e' il Nr di una scheda del foglio delle schede: la riga non "
                  "si legge."}});
    c.push_back({Check::CardChoiceMissing, "K-CTR-162", E, N, "Scheda con l'attivazione prima della presa in carico, senza una scelta",
                 {"Scheda {scheda}: l'attivazione ({attivazione}) e' prima della presa in carico ({presa_in_carico}) e il programma non "
                  "sceglie da quando vale: la scheda si ferma. Scelte: --validita attivazione (vale dal {attivazione}), --validita "
                  "presa-in-carico (dal {presa_in_carico}), oppure una data (--validita AAAA-MM-GG); per questa scheda sola "
                  "--validita-scheda con il Nr, un uguale e la scelta."}});
    // K-025: le versioni di una scheda nei messaggi di kzero controlla ("versione 2", "versioni 1, 2").
    const std::string versioni = "{quante_versioni:versione|versioni} {versioni}";
    c.push_back({Check::CardTotalDaysDiffer, "K-CTR-163", A, N, "Tot Giorni diverso dai giorni del calendario",
                 {"Scheda {scheda}: Tot Giorni e' {tot_giorni}, ma il calendario {calendario} con i giorni segnati nel periodo della "
                  "scheda da' {giorni:# giorno|# giorni}: il calendario del committente o quello del pacchetto e' diverso. La scheda va avanti; "
                  "controllare il calendario.",
                  // K-023: la scheda ha delle interruzioni (contate come insieme di giorni).
                  "Scheda {scheda}: Tot Giorni e' {tot_giorni}, ma il calendario {calendario} con i giorni segnati e le interruzioni della "
                  "scheda nel periodo della scheda da' {giorni:# giorno|# giorni}: il calendario del committente o quello del pacchetto, "
                  "o un'interruzione, e' diverso. La scheda va avanti; controllare il calendario e le interruzioni.",
                  // K-025: in kzero controlla, ogni versione del registro (con le versioni che danno lo stesso risultato).
                  "Scheda {scheda} (" + versioni + "): Tot Giorni e' {tot_giorni}, ma il calendario {calendario} con i giorni segnati nel "
                  "periodo della scheda da' {giorni:# giorno|# giorni}: il calendario del committente o quello del pacchetto (anche se "
                  "cambiato dopo la lettura) e' diverso. Controllare il calendario.",
                  "Scheda {scheda} (" + versioni + "): Tot Giorni e' {tot_giorni}, ma il calendario {calendario} con i giorni segnati e le "
                  "interruzioni della scheda nel periodo della scheda da' {giorni:# giorno|# giorni}: il calendario del committente o quello "
                  "del pacchetto (anche se cambiato dopo la lettura), o un'interruzione, e' diverso. Controllare il calendario e le "
                  "interruzioni."}});
    c.push_back({Check::CardListedDateOutside, "K-CTR-164", A, N, "Date della scheda fuori dai giorni segnati o dal calendario",
                 {"Scheda {scheda}: {quante:# data elencata|# date elencate} ({quante:e' il|la prima:} {prima}) {quante:non cade|non cadono} in "
                  "un giorno con la X o non {quante:e' un giorno|sono giorni} del calendario {calendario}: il programma non sceglie quale "
                  "sia giusto. Valgono le date; controllare la copia.",
                  // K-025: in kzero controlla.
                  "Scheda {scheda} (" + versioni + "): {quante:# data elencata|# date elencate} ({quante:e' il|la prima:} {prima}) "
                  "{quante:non cade|non cadono} in un giorno con la X o non {quante:e' un giorno|sono giorni} del calendario {calendario}: il "
                  "programma non sceglie quale sia giusto. Valgono le date; controllare la copia."}});
    c.push_back({Check::CardNewOrChangeOdd, "K-CTR-165", A, N, "Scheda nuova o modifica che non torna con il registro",
                 {"Scheda {scheda}: e' segnata \"scheda nuova\", ma il suo ID c'e' gia' nel registro ({codice}): si legge come versione "
                  "nuova di quella scheda.",
                  "Scheda {scheda}: e' segnata \"modifica\", ma il suo ID non c'e' nel registro: si legge come scheda nuova (forse manca "
                  "la prima versione)."}});
    c.push_back({Check::CardEndedBeforeTaken, "K-CTR-166", A, N, "Scheda gia' finita prima della presa in carico",
                 {"Scheda {scheda}: la disattivazione ({disattivazione}) e' prima della presa in carico: la scheda ha solo giorni "
                  "passati."}});
    c.push_back({Check::CardNrChanged, "K-CTR-167", A, N, "Stesso ID con un Nr diverso",
                 {"Scheda {scheda}: ha l'ID della scheda {codice}, che aveva il Nr {prima}: si legge come versione nuova (i codici della "
                  "versione nuova seguono il Nr nuovo)."}});
    c.push_back({Check::CardChosenBeforeTaken, "K-CTR-168", A, N, "Versione nuova da una data prima della presa in carico",
                 {"Scheda {scheda}: la versione nuova vale dal {dal}, prima della presa in carico ({presa_in_carico}): "
                  "{giornate:cambia # giornata|cambiano # giornate} prima della presa in carico (scelta dell'utente, scritta nel "
                  "registro).",
                  "Scheda {scheda}: la versione nuova vale dal {dal}, prima della presa in carico ({presa_in_carico}): "
                  "{giornate:cambia # giornata|cambiano # giornate} prima della presa in carico e "
                  "{quante_versioni:si toglie la versione|si tolgono le versioni} {versioni}, che {quante_versioni:cominciava|cominciavano} "
                  "da quel giorno in poi (scelta dell'utente, scritta nel registro)."}});
    c.push_back({Check::CardServiceOverlap, "K-CTR-169", A, N, "Schede dello stesso servizio con periodi che si sovrappongono",
                 {"Le schede {scheda} e {altra} sono dello stesso servizio {servizio} e valgono tutte e due dal {dal} al {al}: il "
                  "programma non le unisce (ID diversi). Controllare: forse una delle due va tolta (kzero togli-scheda)."}});
    c.push_back({Check::CardElementChanged, "K-CTR-170", A, N, "Elemento di una scheda diverso dalla scheda",
                 {"Scheda {scheda}, versione {versione}: l'elemento {codice} ({cosa}) non corrisponde piu' alla scheda (cambiato a mano: "
                  "{campo}). Una versione nuova della scheda lo rifara' dalla scheda.",
                  "Scheda {scheda}, versione {versione}: l'elemento {codice} ({cosa}) non c'e' nel pacchetto. Una versione nuova della "
                  "scheda lo rifara'."}});
    c.push_back({Check::CardEscortMissing, "K-CTR-171", A, N, "Accompagnatore che manca su una corsa di una scheda",
                 {"Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore, e il regolamento {regolamento} lo chiede ({fonte}). Il servizio va fatto comunque con "
                  "l'accompagnatore: controllare la scheda.",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore; il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i passeggeri "
                  "({fonte}): dipende dal mezzo, che la scheda non dice.",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore, e il regolamento {regolamento} lo chiede ({fonte}). Il servizio va fatto comunque con "
                  "l'accompagnatore: controllare la scheda.",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore; il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i passeggeri "
                  "({fonte}): dipende dal mezzo, che la scheda non dice.",
                  // K-026: con i posti del mezzo della scheda (4 e 5) e con il mezzo scritto ma non riconosciuto (6 e 7).
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore, e il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i "
                  "passeggeri ({fonte}): il mezzo della scheda, {mezzo}, ne ha {posti_mezzo}. Il servizio va fatto comunque con "
                  "l'accompagnatore: controllare la scheda.",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore, e il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i "
                  "passeggeri ({fonte}): il mezzo della scheda, {mezzo}, ne ha {posti_mezzo}. Il servizio va fatto comunque con "
                  "l'accompagnatore: controllare la scheda.",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore; il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i passeggeri "
                  "({fonte}): dipende dal mezzo, e quello scritto sulla scheda non e' riconosciuto (K-CTR-180).",
                  "Corsa {corsa} (scheda {scheda}): dal passaggio {da} (alle {orario}) a {a} c'e' qualcuno a bordo senza "
                  "l'accompagnatore; il regolamento {regolamento} lo chiede se il mezzo ha piu' di {posti:# posto|# posti} per i passeggeri "
                  "({fonte}): dipende dal mezzo, e quello scritto sulla scheda non e' riconosciuto (K-CTR-180)."},
                 {{2, PA}, {3, PA}, {5, PA}, {7, PA}}});
    c.push_back({Check::CardTripPartKmUnknown, "K-CTR-172", A, N, "Pezzo di una corsa di una scheda con i km non noti",
                 {"Nel turno {turno} c'e' un pezzo della corsa {corsa}, fatta da una scheda: sulla scheda i km di una riga coprono il "
                  "tratto dalla riga prima che ha dei km, e un capo del pezzo non ne ha: i km del pezzo non si sanno (nella giornata "
                  "sono \"non noti\" e i totali dicono \"almeno\").",
                  "Nel turno {turno} c'e' un pezzo della corsa {corsa}, fatta da una scheda: sulla scheda i km di una riga coprono il "
                  "tratto dalla riga prima che ha dei km, e i capi del pezzo non ne hanno: i km del pezzo non si sanno (nella giornata "
                  "sono \"non noti\" e i totali dicono \"almeno\")."}});
    c.push_back({Check::CardProfileInvalid, "K-CTR-173", E, N, "Profilo delle schede ambiguo",
                 {"Nel profilo {profilo} la parola \"{parola}\" vuol dire sia \"sale\" sia \"scende\" (accompagnatore), o c'e' due "
                  "volte.",
                  "Nel profilo {profilo} la parola \"{parola}\" vuol dire sia scheda nuova sia modifica, o c'e' due volte.",
                  "Nel profilo {profilo} il testo di verso e momento \"{parola}\" c'e' due volte.",
                  "Nel profilo {profilo} la cadenza \"{parola}\" c'e' due volte.",
                  "Nel profilo {profilo} la colonna del giorno \"{parola}\" c'e' due volte.",
                  "Nel profilo {profilo} il giorno della colonna \"{parola}\" ha gia' un'altra colonna.",
                  "Nel profilo {profilo} la parola \"{parola}\" e' in due regole del tipo che guardano la stessa colonna (o due volte nella "
                  "stessa regola): una scheda con quella parola farebbe scattare tutte e due. Se le regole danno lo stesso tipo, unirle in "
                  "una; se no, la parola va in una sola."}});
    c.push_back({Check::CardRegisterInvalid, "K-CTR-174", E, N, "Registro delle schede incoerente",
                 {"Le schede {scheda} e {altra} del registro hanno lo stesso ID: due schede con lo stesso ID non possono esserci.",
                  "Nella scheda {scheda} la versione {versione} finisce prima di cominciare, o non viene dopo quella di prima (numero e "
                  "periodo)."}});
    // K-022: la domanda di un gruppo (anche fuori dalle schede).
    c.push_back({Check::DemandSamePlaceTwice, "K-CTR-175", A, N, "Stesso luogo due volte nella domanda di un gruppo",
                 {"Gruppo {gruppo}: il luogo {luogo} e' due volte nella domanda. Unire le voci in una sola (salgono e scendono "
                  "sommati): i controlli contano gia' il luogo una volta sola, con le voci sommate."}});
    // K-023: la coincidenza di una scheda (solo in kzero leggi-schede).
    const std::string legame = " Il legame con quella corsa (stessa persona, che passa da li' dopo) non e' ancora controllato: va visto a mano.";
    const std::string a_voce = " Il punto di trasbordo e' autorizzato solo a voce: manca il documento (K-CTR-043).";
    c.push_back({Check::CardEndsAtTransfer, "K-CTR-176", A, N, "Scheda che finisce o comincia a un punto di trasbordo, senza la sua scuola",
                 {"Scheda {scheda}: la corsa finisce al punto di trasbordo {luogo} senza passare dalla scuola {scuola} dell'intestazione: chi "
                  "scende li' prosegue su un'altra corsa (coincidenza)." + legame,
                  "Scheda {scheda}: la corsa comincia al punto di trasbordo {luogo} senza passare dalla scuola {scuola} dell'intestazione: chi "
                  "sale li' arriva da un'altra corsa (coincidenza)." + legame,
                  "Scheda {scheda}: la corsa finisce al punto di trasbordo {luogo} senza passare dalla scuola {scuola} dell'intestazione: chi "
                  "scende li' prosegue su un'altra corsa (coincidenza)." + legame + a_voce,
                  "Scheda {scheda}: la corsa comincia al punto di trasbordo {luogo} senza passare dalla scuola {scuola} dell'intestazione: chi "
                  "sale li' arriva da un'altra corsa (coincidenza)." + legame + a_voce,
                  // K-025: in kzero controlla (4-7 come 0-3), e la coincidenza che non vale piu' (8 andata, 9 ritorno, D8).
                  "Scheda {scheda} (" + versioni + "): la corsa finisce al punto di trasbordo {luogo} senza passare dalla scuola {scuola} "
                  "dell'intestazione: chi scende li' prosegue su un'altra corsa (coincidenza)." + legame,
                  "Scheda {scheda} (" + versioni + "): la corsa comincia al punto di trasbordo {luogo} senza passare dalla scuola {scuola} "
                  "dell'intestazione: chi sale li' arriva da un'altra corsa (coincidenza)." + legame,
                  "Scheda {scheda} (" + versioni + "): la corsa finisce al punto di trasbordo {luogo} senza passare dalla scuola {scuola} "
                  "dell'intestazione: chi scende li' prosegue su un'altra corsa (coincidenza)." + legame + a_voce,
                  "Scheda {scheda} (" + versioni + "): la corsa comincia al punto di trasbordo {luogo} senza passare dalla scuola {scuola} "
                  "dell'intestazione: chi sale li' arriva da un'altra corsa (coincidenza)." + legame + a_voce,
                  "Scheda {scheda} (" + versioni + "): la corsa finisce a {luogo}, che non e' un punto di trasbordo autorizzato, senza "
                  "passare dalla scuola {scuola} dell'intestazione: la coincidenza non vale (forse l'autorizzazione del punto e' stata tolta "
                  "dopo la lettura). Rileggendo il file la scheda si fermerebbe.",
                  "Scheda {scheda} (" + versioni + "): la corsa comincia a {luogo}, che non e' un punto di trasbordo autorizzato, senza "
                  "passare dalla scuola {scuola} dell'intestazione: la coincidenza non vale (forse l'autorizzazione del punto e' stata tolta "
                  "dopo la lettura). Rileggendo il file la scheda si fermerebbe."}});
    // K-024: il numero dei disabili contro il tipo (nella lettura, con il tipo scelto; in kzero controlla, con il tipo del servizio).
    // Rivela un dato particolare: senza il permesso si conta soltanto.
    c.push_back({Check::CardDisabledMismatch, "K-CTR-177", A, PA, "Numero dei disabili di una scheda che non torna con il tipo",
                 {"Scheda {scheda}: il servizio e' per disabili, ma la scheda scrive 0 disabili a bordo: il tipo o il numero e' sbagliato "
                  "(forse il tipo viene da una regola del profilo che per questa scheda non va bene). Controllare la scheda e il profilo.",
                  "Scheda {scheda}: a bordo ci sono {disabili:# disabile|# disabili} su {persone:# persona|# persone}, ma il servizio e' "
                  "{tipo}: la corsa e' di fatto promiscua. Il gruppo non si divide (la scheda non dice dove salgono i disabili), e i "
                  "controlli che dipendono dal tipo (es. l'accompagnatore che il regolamento chiede per i disabili) non lo vedono. "
                  "Controllare se il tipo e' giusto.",
                  "Scheda {scheda}: il servizio e' per disabili, ma a bordo ci sono anche {altri:# persona che non e' disabile|# persone "
                  "che non sono disabili} ({disabili} disabili su {persone:# persona|# persone}, accompagnatore escluso): la corsa e' di "
                  "fatto promiscua. Controllare il tipo e il numero.",
                  // K-025 (D5-bis): in kzero controlla (3-5 come 0-2), con le versioni.
                  "Scheda {scheda} (" + versioni + "): il servizio e' per disabili, ma la scheda scrive 0 disabili a bordo: il tipo o il "
                  "numero e' sbagliato (forse il tipo viene da una regola del profilo che per questa scheda non va bene). Controllare la "
                  "scheda e il profilo.",
                  "Scheda {scheda} (" + versioni + "): a bordo ci sono {disabili:# disabile|# disabili} su {persone:# persona|# persone}, ma "
                  "il servizio e' {tipo}: la corsa e' di fatto promiscua. Il gruppo non si divide (la scheda non dice dove salgono i "
                  "disabili), e i controlli che dipendono dal tipo (es. l'accompagnatore che il regolamento chiede per i disabili) non lo "
                  "vedono. Controllare se il tipo e' giusto.",
                  "Scheda {scheda} (" + versioni + "): il servizio e' per disabili, ma a bordo ci sono anche {altri:# persona che non e' "
                  "disabile|# persone che non sono disabili} ({disabili} disabili su {persone:# persona|# persone}, accompagnatore "
                  "escluso): la corsa e' di fatto promiscua. Controllare il tipo e il numero."}});
    // K-024 (D8 B): ogni profilo alla versione 1 o 2, di qualsiasi tipo; il testo non dice il tipo (lo direbbe l'avviso stesso).
    c.push_back({Check::CardProfileOldVersion, "K-CTR-178", A, N, "Profilo delle schede alla versione 1 o 2",
                 {"Il profilo delle schede {profilo} e' in profili_schede.json alla versione {versione}: il tipo che da' ai servizi e' un "
                  "dato comune, che vede anche chi non puo' leggere i dati particolari, e insieme al registro delle schede dice il tipo "
                  "di ogni scheda. Passare alla versione 3, che lo tiene tra i dati particolari (basta cambiare \"schema_versione\"; con "
                  "un pacchetto chiuso, kzero esporta e kzero richiudi)."}});
    // K-025 (D2 B): solo nella lettura. Tornare com'era e' un cambio vero (versione nuova), ma forse il file e' vecchio.
    c.push_back({Check::CardSameAsOlderVersion, "K-CTR-179", A, N, "Scheda uguale a una versione di prima, non all'ultima",
                 {"Scheda {scheda}: e' uguale alla versione {versione} della scheda {codice}, non all'ultima (la {ultima}): si legge come "
                  "versione nuova (tornare com'era e' un cambio vero). Se il file e' vecchio, rileggere quello giusto prima di scrivere."}});
    // K-026: il mezzo della scheda (la targa scritta dal committente). Nella lettura (0-4, schede scritte o completate) e in kzero controlla
    // (5-9, ogni versione, con le versioni). Comune: targhe, mezzi, aziende e prestiti sono dati comuni.
    const std::string rileggere = " Rileggendo il file il mezzo si aggiunge alla copia dell'ultima versione, senza una versione nuova.";
    c.push_back({Check::CardVehicleNotRecognized, "K-CTR-180", A, N, "Mezzo della scheda non riconosciuto, o in prestito solo per una parte dei giorni",
                 {"Scheda {scheda}: il mezzo scritto \"{targa}\" non e' la targa di nessun mezzo dell'azienda {azienda} del contratto ne' di un "
                  "mezzo in prestito a lei: il mezzo della scheda non e' riconosciuto (il programma non indovina). Controllare la targa sulla "
                  "scheda, o aggiungere il mezzo al pacchetto (mezzi.json)." + rileggere,
                  "Scheda {scheda}: la targa \"{targa}\" e' del mezzo {mezzo} dell'azienda {azienda_mezzo}, che nei giorni di servizio della "
                  "versione non e' in prestito all'azienda {azienda} del contratto: il mezzo della scheda non e' riconosciuto. Se il mezzo lavora "
                  "per l'azienda del contratto, scrivere il prestito (mezzi.json)." + rileggere,
                  "Scheda {scheda}: la targa \"{targa}\" e' su piu' mezzi del pacchetto ({mezzi}): il mezzo della scheda non e' riconosciuto, il "
                  "programma non sceglie. Una targa vera e' unica: correggere i mezzi (mezzi.json)." + rileggere,
                  "Scheda {scheda}: il mezzo scritto \"{targa}\" e' {mezzo}, dell'azienda {azienda_mezzo}, e il prestito all'azienda {azienda} del "
                  "contratto non copre {giorni:# giorno|# giorni} di servizio della versione (il primo e' il {primo}): il mezzo e' riconosciuto, "
                  "ma in quei giorni l'azienda non lo puo' usare. Controllare il prestito (mezzi.json).",
                  "Scheda {scheda}: la cella del mezzo \"{targa}\" comincia con la targa del mezzo {mezzo} ma ha altro dopo: nel modello si "
                  "scrive solo la targa, senza la descrizione. Il mezzo della scheda non e' riconosciuto (il programma non indovina): correggere "
                  "la copia e rileggere il file.",
                  // In kzero controlla, con le versioni (K-025).
                  "Scheda {scheda} (" + versioni + "): il mezzo scritto \"{targa}\" non e' riconosciuto (alla lettura non era la targa di un "
                  "mezzo dell'azienda {azienda} del contratto o in prestito a lei, o era su piu' mezzi). Controllare la targa e i mezzi del "
                  "pacchetto (mezzi.json).",
                  "Scheda {scheda} (" + versioni + "): il mezzo scritto \"{targa}\" non era riconosciuto alla lettura, ma oggi e' il mezzo "
                  "{mezzo}." + rileggere,
                  "Scheda {scheda} (" + versioni + "): il mezzo scritto \"{targa}\" era {mezzo} alla lettura, e non c'e' piu' nel "
                  "pacchetto. Rimetterlo (mezzi.json), oppure rileggere il file: se la targa e' di un altro mezzo dell'azienda {azienda} del "
                  "contratto (o in prestito a lei), si aggiunge alla copia dell'ultima versione.",
                  "Scheda {scheda} (" + versioni + "): il mezzo scritto \"{targa}\" e' {mezzo}, dell'azienda {azienda_mezzo}, e oggi nei giorni "
                  "di servizio della versione non e' in prestito all'azienda {azienda} del contratto (forse il prestito e' stato tolto o "
                  "cambiato dopo la lettura). Controllare il prestito (mezzi.json).",
                  "Scheda {scheda} (" + versioni + "): il mezzo scritto \"{targa}\" e' {mezzo}, dell'azienda {azienda_mezzo}, e oggi il prestito "
                  "all'azienda {azienda} del contratto non copre {giorni:# giorno|# giorni} di servizio della versione (il primo e' il "
                  "{primo}). Controllare il prestito (mezzi.json)."}});
}

// K-027: i punti degli utenti dell'elenco (su quale scheda e a quale passaggio salgono o scendono) e il confronto con i numeri delle
// schede (kzero controlla e kzero confronta-schede). Tutti dati comuni: codici degli utenti, schede, luoghi, giorni; mai un nome. Nessuna
// correzione automatica: ne' della scheda ne' dell'elenco.
void aggiungi_punti(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune;
    const std::string dettaglio = " Il dettaglio, giorno per giorno: kzero confronta-schede. Il programma non corregge ne' la scheda ne' l'elenco.";
    const std::string chi = "L'utente {utente}, tratta {tratta}: ";
    const std::string riscrivere = " Scrivere il punto giusto (kzero proponi-punti, poi kzero conferma-punti o kzero assegna-punto).";
    c.push_back({Check::PointsCountsDiffer, "K-CTR-181", A, N, "Numeri della scheda diversi dagli utenti con il punto",
                 {"Scheda {scheda} (versione {versione}): in {passaggi:# passaggio|# passaggi} i numeri della scheda sono diversi da quelli "
                  "degli utenti con il punto li', {giorni}. Il primo: {luogo} ({volta}a volta, alle {orario}), sulla scheda salgono "
                  "{scheda_salgono} e scendono {scheda_scendono}, con il punto salgono {salgono} e scendono {scendono}." + dettaglio,
                  "Scheda {scheda} (versione {versione}): alla scuola (scuola di scarico) in {passaggi:# passaggio|# passaggi} i numeri della "
                  "scheda sono diversi da quelli degli utenti di quella scuola con il punto sulla scheda, {giorni}. Il primo: {luogo} "
                  "({volta}a volta, alle {orario}), sulla scheda scendono {scheda_scendono} e salgono {scheda_salgono}, con il punto scendono "
                  "{scendono} e salgono {salgono}." + dettaglio}});
    c.push_back({Check::PointsPassageEmpty, "K-CTR-182", A, N, "Passaggio con persone sulla scheda e nessun utente con il punto",
                 {"Scheda {scheda} (versione {versione}): al passaggio {luogo} ({volta}a volta, alle {orario}) sulla scheda "
                  "{numero:sale # persona|salgono # persone}, e nessun utente ha il punto li', {giorni}. Forse manca un punto: kzero proponi-punti.",
                  "Scheda {scheda} (versione {versione}): al passaggio {luogo} ({volta}a volta, alle {orario}) sulla scheda "
                  "{numero:scende # persona|scendono # persone}, e nessun utente ha il punto li', {giorni}. Forse manca un punto: kzero proponi-punti."}});
    c.push_back({Check::PointsMissing, "K-CTR-183", A, N, "Utente con diritto al servizio senza un punto",
                 {"L'utente {utente} e' attivo e ha la tratta {tratta} della nostra azienda, ma non ha un punto {giorni} (giorni in cui "
                  "viaggia, dai suoi orari): ha diritto al servizio." + riscrivere,
                  "L'utente {utente} e' sospeso e sbloccato per la tratta {tratta}, ma non ha un punto {giorni} (giorni sbloccati in cui "
                  "viaggia, dai suoi orari)." + riscrivere,
                  "L'utente {utente} ha la tratta {tratta} della nostra azienda, senza orari (i giorni in cui viaggia non si sanno) e senza "
                  "nessun punto per la tratta: ha diritto al servizio." + riscrivere}});
    c.push_back({Check::PointsNotValid, "K-CTR-184", A, N, "Punto che non vale",
                 {chi + "il punto e' sulla scheda {scheda} a {luogo} ({volta}a volta), ma la versione {versione} passa da li' "
                        "{volte:# volta|# volte}: quel passaggio non c'e', {giorni}. Non contato." + riscrivere,
                  chi + "la scheda {scheda} del suo punto (versione {versione}) non gira {giorni}, e lui viaggia (dai suoi orari): in quei "
                        "giorni e' senza punto." + riscrivere,
                  chi + "la scheda {scheda} del suo punto non ha una versione in vigore {giorni}, e lui viaggia (dai suoi orari): in quei "
                        "giorni e' senza punto." + riscrivere,
                  chi + "il punto e' su una scheda con l'ID \"{id}\", che non e' nel registro delle schede (forse tolta): il punto non vale." +
                        riscrivere,
                  // K-029: la scheda del committente sostituita da una scheda della ditta, e la scheda della ditta fuori per una scelta.
                  chi + "la scheda {scheda} del suo punto e' sostituita dalla scheda della ditta {ditta} {giorni}: in quei giorni il punto "
                        "non conta, e lui viaggia (dai suoi orari). Il programma non lo sposta." + riscrivere,
                  chi + "la scheda della ditta {scheda} del suo punto e' fuori dai conti {giorni} (vale la scheda del committente "
                        "{committente}): in quei giorni e' senza punto." + riscrivere}});
    c.push_back({Check::PointsPassageChanged, "K-CTR-185", A, N, "Passaggio del punto forse cambiato tra le versioni della scheda",
                 {chi + "il punto e' a {luogo} ({volta}a volta) sulla scheda {scheda}, confermato sulla versione {confermata}, che passa da li' "
                        "{volte_prima:# volta|# volte}; la versione {versione} ci passa {volte:# volta|# volte}: forse e' un altro passaggio. Il "
                        "programma non lo riaggancia: non contato {giorni}. Confermare di nuovo il punto (kzero assegna-punto).",
                  chi + "il punto a {luogo} ({volta}a volta) e' stato confermato sulla versione {confermata} della scheda {scheda}, che non c'e' "
                        "piu' (tolta): il passaggio non si riconosce nella versione {versione}. Non contato {giorni}. Confermare di nuovo il "
                        "punto (kzero assegna-punto)."}});
    c.push_back({Check::PointsSuspendedNoUnlock, "K-CTR-186", A, N, "Utente sospeso con un punto, senza sblocco",
                 {"L'utente {utente} e' sospeso e ha un punto sulla scheda {scheda} per la tratta {tratta}, ma non e' sbloccato {giorni}: "
                  "non contato (un sospeso viaggia solo se sbloccato). Se il committente lo sblocca: kzero sblocco."}});
    c.push_back({Check::PointsDoubleNoConsent, "K-CTR-187", A, N, "Doppia tratta senza il consenso del committente",
                 {chi + "dal {dal} il punto ha luoghi diversi in giorni diversi (doppia tratta) senza il consenso del committente. "
                        "Riscrivere il punto con il consenso (kzero assegna-punto, riga \"consenso:\")."}});
    c.push_back({Check::PointsInconsistent, "K-CTR-188", A, N, "Punto incoerente con l'utente o con la tratta",
                 {chi + "la scheda {scheda} del suo punto e' del committente {committente}, non di quello del suo elenco: non contato "
                        "{giorni}." + riscrivere,
                  chi + "la scheda {scheda} del suo punto e' di un contratto di un'altra azienda, mentre per l'elenco la tratta e' "
                        "dell'azienda {azienda} (o non e' piu' nei suoi percorsi): non contato {giorni}." + riscrivere,
                  chi + "la scheda {scheda} del suo punto (versione {versione}) va nel verso opposto a quello della tratta: non contato "
                        "{giorni}." + riscrivere,
                  chi + "la scheda {scheda} del suo punto (versione {versione}) non porta alla sua scuola {scuola} dopo il passaggio del punto "
                        "(al ritorno: non parte dalla sua scuola prima): contato dove sale (al ritorno, dove scende), non alla scuola, "
                        "{giorni}." + riscrivere,
                  chi + "la scheda {scheda} del suo punto (versione {versione}) finisce (al ritorno: comincia) al punto di trasbordo della "
                        "sua scuola (coincidenza, K-023): contato li', {giorni}. Il proseguimento con l'altra scheda non e' ancora controllato: "
                        "va visto a mano."}});
    c.push_back({Check::PointsDaysUnknown, "K-CTR-189", A, N, "Giorni in cui l'utente viaggia non noti",
                 {"L'utente {utente} ha la tratta {tratta} della nostra azienda senza orari nell'elenco: i giorni in cui viaggia non si sanno "
                  "(il programma non li inventa). Nel confronto conta in tutti i giorni in cui gira la scheda del suo punto.",
                  "L'utente {utente} ha gli orari della tratta {tratta}, ma nessuna scheda del committente passa dalla sua scuola {scuola}: i "
                  "giorni di scuola (i calendari di base delle schede) non si sanno, e il programma non controlla giorno per giorno se ha un "
                  "punto."}});
    c.push_back({Check::StreetTableInvalid, "K-CTR-190", E, N, "Stradario incoerente",
                 {"Nello stradario dell'azienda {azienda} una riga c'e' due volte.",
                  "Nello stradario dell'azienda {azienda} una riga ha insieme la scuola e il grado: se ne scrive uno solo.",
                  "L'azienda {azienda} ha due stradari: uno solo per azienda.",
                  "Nello stradario dell'azienda {azienda} il punto {punto} e' un luogo privato (una casa): il punto di raccolta e' un luogo "
                  "pubblico.",
                  "Nello stradario dell'azienda {azienda} i civici di una riga (dal {dal} al {al}) finiscono prima di cominciare."}});
}

// K-031: le schede persona (schede_persona.json e i loro profili). Nessun nome nei messaggi (solo i codici PT e SP): il nome di una persona
// con la sua scheda direbbe la disabilita' (D3). Lo stesso nome (210) e il nome diverso (215) rivelano un dato personale; l'eccezione di
// consegna (211) un dato particolare.
void aggiungi_schede_persona(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PE = Classe::Personale, PA = Classe::Particolare;
    const std::string dove = "Riga {riga} del file (scheda {scheda}): ";
    const std::string col = " (colonna \"{colonna}\")";
    const std::string ferma = ": la riga si ferma (le altre del file vanno avanti). Correggere il file, o il comando, e rileggere.";
    c.push_back({Check::PersonCardRowStopped, "K-CTR-205", E, N, "Riga della scheda persona che non si legge",
                 {dove + "una cella" + col + " ha un errore di Excel, e' troppo lunga o non si legge" + ferma,
                  dove + "il Numero" + col + " e' vuoto" + ferma,
                  dove + "l'anno" + col + " e' vuoto o non ha la forma del profilo" + ferma,
                  dove + "la persona" + col + " e' vuota" + ferma,
                  dove + "la data" + col + " e' vuota o scritta male" + ferma,
                  dove + "l'Al" + col + " e' prima del Dal" + ferma,
                  dove + "il periodo esce dagli anni della scheda" + col + ferma,
                  dove + "non si capisce il verso: la casa (cella vuota o parola della casa del profilo) deve stare in partenza o in arrivo, "
                         "non in tutte e due ne' in nessuna" + col + ferma,
                  dove + "l'ora" + col + " e' scritta male" + ferma,
                  dove + "l'ora" + col + " ha una data diversa dalla data finta del profilo" + ferma,
                  dove + "un giorno ha un'ora, ma non quella di riferimento" + col + " (l'arrivo all'andata, la partenza al ritorno)" + ferma,
                  dove + "nessun giorno ha un'ora" + ferma,
                  dove + "la casella si/no" + col + " non e' vero/falso ne' una parola del profilo" + ferma,
                  dove + "tra due separatori delle ditte" + col + " non c'e' niente" + ferma,
                  dove + "lo stesso Numero, con lo stesso anno, e' su piu' righe del file: non si sa quale sia" + ferma,
                  dove + "la scheda c'e' gia' ({codice}) con un altro contratto ({contratto})" + ferma,
                  dove + "il Dal ({dal}) e' prima della presa in carico ({presa_in_carico}) e il programma non sceglie da quando vale. "
                         "Scelte: --validita attivazione, --validita presa-in-carico o una data; per questa scheda sola --validita-scheda con il "
                         "Numero, un uguale e la scelta" + ferma,
                  dove + "la data scelta ({scelta}) e' prima del Dal ({dal})" + ferma,
                  dove + "la data scelta ({scelta}) e' dopo l'Al ({al})" + ferma,
                  dove + "la versione nuova, o quella di prima accorciata, non avrebbe nessun giorno: scegliere un'altra data o togliere la "
                         "versione di prima (kzero togli-scheda-persona)" + ferma,
                  dove + "--stessa-persona la lega alla scheda {altra} del file, che si e' fermata" + ferma}});
    c.push_back({Check::PersonCardExpired, "K-CTR-206", A, N, "Scheda persona che finisce prima del periodo",
                 {"La scheda persona {scheda} finisce il {fine}, prima della fine del periodo del pacchetto, e nessun'altra scheda della stessa "
                  "persona continua quel verso: forse serve la scheda nuova del committente.",
                  "La scheda persona {scheda} finisce il {fine}, prima della fine del periodo del pacchetto, e nessun'altra scheda della stessa "
                  "persona continua quel verso; la scheda dice che si rinnova ogni anno: aspettare la scheda nuova del committente e rileggere "
                  "il file."}});
    c.push_back({Check::PersonTripsUndecided, "K-CTR-207", A, N, "Viaggi da decidere",
                 {"Scheda persona {scheda}: {viaggi:# viaggio da decidere|# viaggi da decidere} nel periodo (il primo il {primo}; giorni: "
                  "{giorni}): chi fa il viaggio? Il file non lo dice (kzero chi-fa-viaggio)."}});
    c.push_back({Check::PersonTimesProvisional, "K-CTR-208", A, N, "Orari provvisori dei nostri viaggi",
                 {"Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} della nostra ditta con l'orario ancora provvisorio (il primo il "
                  "{primo}; giorni: {giorni}): confermarlo o cambiarlo (kzero orario-persona)."}});
    c.push_back({Check::PersonClientChanged, "K-CTR-209", A, N, "Il committente ha cambiato dopo la scelta della ditta",
                 {"Scheda persona {scheda}: il committente ha cambiato l'orario di riferimento dopo la scelta della ditta (dal {primo}; giorni: "
                  "{giorni}). La scelta resta finche' una persona non sceglie di nuovo (kzero orario-persona).",
                  "Scheda persona {scheda}: il committente ha cambiato le ditte dopo la scelta su chi fa il viaggio (dal {primo}; giorni: "
                  "{giorni}). La scelta resta finche' una persona non sceglie di nuovo (kzero chi-fa-viaggio)."}});
    c.push_back({Check::PersonMaybeSame, "K-CTR-210", A, PE, "Stessa persona?",
                 {"Le persone {persona} e {altra} hanno lo stesso nome: sono la stessa persona? Il programma non le unisce mai da solo "
                  "(kzero stessa-persona; con --no se sono due persone diverse).",
                  "Le persone {persona} e {altra} hanno nomi molto simili: forse sono la stessa persona? Il programma non le unisce mai da solo "
                  "(kzero stessa-persona; con --no se sono due persone diverse)."}});
    c.push_back({Check::PersonDeliveryEnding, "K-CTR-211", A, PA, "Eccezione alla consegna che finisce prima del periodo",
                 {"L'eccezione alla consegna della persona {persona} finisce il {fine}, prima della fine del periodo del pacchetto: dopo torna "
                  "la consegna a un responsabile (kzero consegna-persona per rinnovarla, con il documento)."}});
    c.push_back({Check::PersonCardNoOurs, "K-CTR-212", A, N, "Scheda persona senza viaggi nostri",
                 {"Scheda persona {scheda}: nel periodo nessun viaggio e' della nostra ditta (li fa un'altra ditta): non entra nei nostri conti. "
                  "Resta visibile."}});
    c.push_back({Check::PersonSideUnrecognized, "K-CTR-213", A, N, "Partenza o arrivo non riconosciuti",
                 {"Scheda {scheda}: la partenza non e' un luogo del pacchetto (nessuna scuola, centro o luogo pubblico con quel codice o quel "
                  "nome, o piu' di uno): resta il testo del file (dato personale). La riga non si ferma.",
                  "Scheda {scheda}: l'arrivo non e' un luogo del pacchetto (nessuna scuola, centro o luogo pubblico con quel codice o quel nome, "
                  "o piu' di uno): resta il testo del file (dato personale). La riga non si ferma.",
                  "Scheda {scheda}: ne' la partenza ne' l'arrivo sono luoghi del pacchetto: restano i testi del file (dati personali). La riga "
                  "non si ferma."}});
    const std::string comandi = " Il file lo scrivono i comandi delle schede persona: va rimesso com'era.";
    c.push_back({Check::PersonCardsInvalid, "K-CTR-214", E, N, "Schede persona incoerenti",
                 {"Il codice {codice} e' ripetuto, non ha la forma PT-000001 o SP-000001, o e' oltre l'ultimo numero dato." + comandi,
                  "La scheda persona {codice} rimanda a una persona che non c'e' o che e' stata unita a un'altra." + comandi,
                  "La scheda persona {codice}: la versione {versione} non torna (periodo, giorni, ore, verso, luoghi o ditte)." + comandi,
                  "La scheda persona {codice}: due scelte per il {giorno} con lo stesso giorno di inizio, o una scelta che non torna." + comandi,
                  "La sospensione per {codice}: quello che sospende non c'e', o il periodo e' rovesciato." + comandi,
                  "L'eccezione alla consegna della persona {codice}: la persona o il luogo non ci sono, il periodo e' rovesciato, o manca il "
                  "documento o chi l'ha autorizzata." + comandi,
                  "La decisione sulla persona {codice}: una delle due persone non c'e', o sono la stessa." + comandi,
                  "La scheda persona {codice}: il contratto non c'e' o e' di un altro committente." + comandi,
                  "La scheda persona {codice}: un'altra scheda ha lo stesso committente, lo stesso Numero e lo stesso anno." + comandi,
                  "La persona {codice} e' unita a una persona che non c'e', a se stessa o in un giro." + comandi,
                  "La deroga della scheda persona {codice}: la scheda non c'e', il periodo e' rovesciato, non ha giorni o \"dalle\" e' dopo "
                  "\"alle\"." + comandi,
                  // K-033
                  "La casa della persona {codice} dal {dal}: la persona non c'e', la casa non e' un luogo privato porta a porta di luoghi.json, "
                  "una persona di \"anche per\" non c'e', o un'altra voce non sostituita ha lo stesso giorno." + comandi,
                  "Il punto {codice}: il codice e' ripetuto, non ha la forma PU-000001 o e' oltre l'ultimo numero dato; oppure la persona o il "
                  "luogo non ci sono, il luogo e' un ricovero, il periodo e' rovesciato, o un altro punto della persona vale negli stessi giorni "
                  "e nello stesso verso." + comandi,
                  "Il punto {codice}: per scendere fuori casa manca il documento della famiglia, o un'eccezione alla consegna rimanda al punto "
                  "ma il punto non c'e' o ha un altro luogo." + comandi,
                  "La correzione dell'indirizzo o il \"visto\" per {codice}: la casa non e' un luogo privato porta a porta, o la scheda non "
                  "c'e'." + comandi,
                  // K-034
                  "I legami della scheda persona {codice} non tornano: la scheda persona non c'e' o ha due elenchi; due voci che contano hanno "
                  "lo stesso giorno di inizio; una voce finisce prima di cominciare, e' sostituita e tolta insieme, o e' sostituita, tolta o "
                  "accorciata senza data, riferimento o utente; una regola ha l'elenco dei giorni vuoto, la volta 0 o un luogo che non c'e'; "
                  "due regole della stessa voce hanno un giorno in comune." + comandi,
                  // K-037
                  "Il visto sull'ora della scheda persona {codice} ({giorno}, dal {dal}) non torna: un altro visto ha lo stesso giorno e lo stesso "
                  "dal, la volta e' 0, o l'ora della scheda e' uguale all'orario della ditta." + comandi,
                  "Il visto sull'ora della scheda persona {codice} ({giorno}, dal {dal}): manca il motivo, o e' vuoto." + comandi},
                 {{10, PA}, {13, PA}, {17, PA}}});
    c.push_back({Check::PersonNameDiffers, "K-CTR-215", A, PE, "Nome diverso da quello della persona",
                 {"Scheda {scheda}: il nome scritto nel file e' diverso da quello della persona {persona}. La persona non cambia da sola: "
                  "se va corretto, kzero cambia-persona."}});
    c.push_back({Check::PersonManualKept, "K-CTR-216", A, N, "Modifica a mano e file del committente",
                 {"Scheda {scheda} ({codice}): il file e' uguale a quello di prima della modifica a mano: la modifica a mano (versione "
                  "{versione}) resta. Il committente non l'ha ancora fatta sua.",
                  "Scheda {scheda} ({codice}): il committente ha cambiato la scheda dopo la modifica a mano: vale la versione nuova del file "
                  "({versione}); la modifica a mano resta nella storia."}});
    c.push_back({Check::PersonChoiceVoid, "K-CTR-217", A, N, "Scelta su un viaggio che la scheda non ha piu'",
                 {"Scheda persona {scheda}: la scelta sull'orario del {giorno} (dal {dal}) riguarda un viaggio che la scheda non ha piu'.",
                  "Scheda persona {scheda}: la scelta su chi fa il viaggio del {giorno} (dal {dal}) riguarda un viaggio che la scheda non ha "
                  "piu'."}});
    c.push_back({Check::PersonProfileInvalid, "K-CTR-218", E, N, "Profilo delle schede persona che non torna",
                 {"Il profilo delle schede persona {profilo} c'e' due volte.",
                  "Il profilo delle schede persona {profilo}: il committente {committente} non c'e'.",
                  "Il profilo delle schede persona {profilo}: l'azienda {azienda} della tabella delle ditte non c'e'.",
                  "Il profilo delle schede persona {profilo}: lo stesso giorno e' scritto due volte, o due colonne hanno lo stesso titolo "
                  "(\"{titolo}\")."}});
}

// K-032: le finestre orarie dei centri e delle scuole per le schede persona, e il calendario del luogo. Messaggi solo con i codici: una
// scheda non sta mai accanto alla sua scuola o al suo centro (il legame direbbe la disabilita'); i controlli per scuola o centro non dicono
// la scheda. Il fatto che un orario della ditta sia fuori dalla regola senza deroga (220) e le deroghe (222) sono dati particolari: senza i
// dati particolari si contano soltanto (D9). Dal K-035 anche l'ora della scheda servizio del legame: K-CTR-219 variante 2 (comune) e K-CTR-220
// varianti 2 e 3 (particolari come la 0 e la 1); il messaggio dice la scheda persona e la scheda servizio, mai il centro. Dal K-039, con la
// catena, l'ora della scheda B: K-CTR-219 variante 3 e K-CTR-220 varianti 4 e 5, con la scheda A e la scheda B.
void aggiungi_finestre(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PA = Classe::Particolare;
    const std::string quando = " (il primo il {primo}; giorni: {giorni})";
    const std::string viaggi = "{viaggi:# viaggio|# viaggi}";
    c.push_back({Check::WindowOutsideHard, "K-CTR-219", A, N, "Orario fuori dall'orario del centro",
                 {"Scheda persona {scheda}: " + viaggi + " della ditta con l'orario fuori dall'orario del centro" + quando +
                      ": all'andata l'arrivo non puo' essere prima dell'apertura ne' dopo la chiusura, al ritorno la partenza non puo' essere "
                      "dopo la chiusura ne' prima dell'apertura. Nessuna deroga lo ammette: cambiare l'orario (kzero orario-persona).",
                  "Scheda persona {scheda}: " + viaggi + " con l'orario provvisorio del committente fuori dall'orario del centro" + quando +
                      ": il calcolo non lo usa mai. Chiedere al committente o scegliere un altro orario (kzero orario-persona).",
                  // K-035: l'ora della scheda servizio del legame (la riga dove la persona scende all'andata, dove sale al ritorno).
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda servizio {scheda_servizio} del legame fuori dall'orario del centro" +
                      quando + ": il mezzo arriva (andata) o parte (ritorno) prima dell'apertura o dopo la chiusura. Nessuna deroga lo ammette e "
                      "il calcolo non usa mai quell'ora: chiedere al committente o legare la persona a un'altra scheda (kzero proponi-legami).",
                  // K-039: con la catena l'ora al centro e' della scheda B (la riga dove la persona scende da B all'andata, dove sale su B al
                  // ritorno).
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda B {scheda_b} della catena con la scheda A {scheda_servizio} fuori "
                      "dall'orario del centro" + quando + ": la scheda B arriva (andata) o parte (ritorno) prima dell'apertura o dopo la chiusura. "
                      "Nessuna deroga lo ammette e il calcolo non usa mai quell'ora: chiedere al committente o completare il legame con un'altra "
                      "scheda B (kzero proponi-legami)."}});
    c.push_back({Check::WindowCompanyOutsideRule, "K-CTR-220", A, PA, "Orario della ditta o della scheda legata fuori dalla regola, senza deroga",
                 {"Scheda persona {scheda}: " + viaggi + " della ditta con l'orario fuori dalla regola del centro (o dal bordo della ditta) e "
                      "senza una deroga" + quando + ": serve una deroga (kzero deroga-persona) o un altro orario (kzero orario-persona).",
                  "Scheda persona {scheda}: " + viaggi + " della ditta con l'orario fuori dalla regola del centro dopo la fine della sua deroga, "
                      "scaduta il {fine}" + quando + ": rinnovare la deroga (kzero deroga-persona) o scegliere un altro orario.",
                  // K-035: l'ora della scheda servizio del legame (senza il bordo della ditta, che vale solo per gli orari della ditta).
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda servizio {scheda_servizio} del legame fuori dalla regola del "
                      "centro e senza una deroga" + quando + ": serve una deroga (kzero deroga-persona), un'altra ora del committente o un'altra "
                      "scheda.",
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda servizio {scheda_servizio} del legame fuori dalla regola del "
                      "centro dopo la fine della sua deroga, scaduta il {fine}" + quando + ": rinnovare la deroga (kzero deroga-persona) o "
                      "chiedere un'altra ora.",
                  // K-039: con la catena, l'ora della scheda B (particolari come le altre: le deroghe decidono).
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda B {scheda_b} della catena con la scheda A {scheda_servizio} fuori "
                      "dalla regola del centro e senza una deroga" + quando + ": serve una deroga (kzero deroga-persona), un'altra ora del "
                      "committente o un'altra scheda B.",
                  "Scheda persona {scheda}: " + viaggi + " con l'ora della scheda B {scheda_b} della catena con la scheda A {scheda_servizio} fuori "
                      "dalla regola del centro dopo la fine della sua deroga, scaduta il {fine}" + quando + ": rinnovare la deroga (kzero "
                      "deroga-persona) o chiedere un'altra ora."}});
    c.push_back({Check::WindowClientOutsideRule, "K-CTR-221", A, N, "Orario provvisorio del committente fuori dalla regola",
                 {"Scheda persona {scheda}: " + viaggi + " con l'orario provvisorio del committente fuori dalla regola del centro" + quando +
                  ": e' un orario da confermare. Il calcolo non lo usa finche' la ditta non sceglie un orario (kzero orario-persona) o non "
                  "c'e' una deroga."}});
    c.push_back({Check::WindowDerogationUseless, "K-CTR-222", A, PA, "Deroga che non serve o che esce dall'orario del centro",
                 {"La deroga della scheda persona {scheda} (dal {dal} al {al}) non serve: nei viaggi del periodo i suoi orari sono gia' ammessi "
                  "dalla regola, o nei suoi giorni non ci sono viaggi. Si puo' togliere (kzero deroga-persona --togli).",
                  "La deroga della scheda persona {scheda} (dal {dal} al {al}) esce dall'orario del centro in " + viaggi + quando +
                      ", per esempio perche' l'orario del centro e' cambiato: la parte fuori non conta."}});
    c.push_back({Check::WindowCompanyInvalid, "K-CTR-223", E, N, "Bordo della ditta che non torna",
                 {"Il bordo della ditta {azienda} per {scuola} ({andata} minuti all'andata, {ritorno} al ritorno) e' piu' largo della regola "
                  "del regolamento {regolamento} ({andata_regola} e {ritorno_regola} minuti): il bordo della ditta puo' solo stringere la regola.",
                  "Il bordo della ditta {azienda} per {scuola} non ha la forma della regola del regolamento {regolamento}: con l'orario fisso "
                  "si scrive l'anticipo (anticipo_minuti), con la finestra i minuti (andata_minuti e ritorno_minuti). Non vale.",
                  "Il bordo della ditta {azienda} e' scritto per {scuola}, che e' una scuola: il bordo della ditta vale solo per i centri. Non "
                  "vale.",
                  "Il bordo della ditta {azienda} per {scuola} e' scritto due volte: vale il primo."}});
    c.push_back({Check::WindowRuleMissing, "K-CTR-224", A, N, "Regola della finestra mancante",
                 {"Il regolamento del contratto {contratto} non ha la regola della finestra per il tipo di centro di {scuola} ({tipo}): per " +
                      viaggi + " delle schede persona" + quando + " vale solo l'orario del centro.",
                  "Il contratto {contratto} non ha un regolamento con la regola per {scuola} (la finestra dei centri; per una scuola, le "
                  "attese): per " + viaggi + " delle schede persona" + quando +
                      " vale solo l'orario del centro (per una scuola: nessun controllo)."}});
    c.push_back({Check::WindowUncheckable, "K-CTR-225", A, N, "Finestra non controllabile",
                 {"Scheda persona {scheda}: per " + viaggi + quando +
                      " la finestra non si controlla: il luogo che conta (l'arrivo all'andata, la partenza al ritorno) non e' una scuola o un "
                      "centro del pacchetto, o non e' riconosciuto.",
                  "Nel luogo {luogo} ci sono piu' scuole o centri: per " + viaggi + " delle schede persona" + quando +
                      " la finestra non si controlla (il programma non ne sceglie uno).",
                  "{scuola} non ha l'orario di " + viaggi + " delle schede persona" + quando +
                      ", o ne ha due che valgono insieme: la finestra non si controlla.",
                  "Il centro {scuola} ha l'orario fisso (appuntamenti) ma non ha l'orario di apertura di " + viaggi + " delle schede persona" +
                      quando + ": l'orario del centro non si controlla; la regola dell'appuntamento si'."}});
    c.push_back({Check::WindowCalendarMissing, "K-CTR-226", A, N, "Calendario della scuola o del centro",
                 {"{scuola} non ha un calendario (scuole.json, campo calendario): " + viaggi + " delle schede persona" + quando +
                      " si contano in tutti i giorni della scheda, anche nelle chiusure.",
                  "Il calendario di {scuola} non copre " + viaggi + " delle schede persona" + quando +
                      ": in quei giorni si contano come senza calendario."}});
    c.push_back({Check::WindowSuspensionDouble, "K-CTR-227", A, N, "Sospensione per luogo doppione del calendario",
                 {"La sospensione per il luogo {luogo} dal {dal} al {al} non toglie nessun giorno in piu' del calendario {calendario}: si "
                  "puo' togliere (kzero sospendi-schede-persona --togli). Non smette mai di valere da sola."}});
    c.push_back({Check::WindowCenterTimesInvalid, "K-CTR-228", E, N, "Orari del centro fuori dall'orario di apertura",
                 {"{scuola}: l'arrivo richiesto ({arrivo_entro}) e' prima dell'apertura ({apertura}).",
                  "{scuola}: l'orario autorizzato {orario} e' fuori dall'orario del centro ({apertura}-{chiusura}): non vale."}});
    c.push_back({Check::WindowRuleRepeated, "K-CTR-229", E, N, "Tipo di centro ripetuto nella finestra dei centri",
                 {"Il regolamento {regolamento}: il tipo di centro \"{tipo}\" e' scritto in due valori della finestra dei centri: non si "
                  "sa quale vale."}});
}

// K-033: la casa e il punto della persona delle schede persona. Messaggi solo con i codici (persone, schede, case, punti, contratti): mai un
// indirizzo. Senza i due permessi le case e i punti privati non si leggono (legati): i controlli sull'indirizzo non sono verificati. Il
// documento della famiglia e l'eccezione alla consegna sono dati particolari: senza i dati particolari si contano soltanto.
void aggiungi_case(std::vector<DefinizioneControllo>& c) {
    const Livello A = Livello::Avviso;
    const Classe N = Classe::Comune, PE = Classe::Personale, PA = Classe::Particolare;
    c.push_back({Check::PersonWithoutHome, "K-CTR-230", A, N, "Persona senza casa",
                 {"Scheda persona {scheda}: la persona {persona} non ha una casa scritta per nessuno dei suoi {viaggi:# viaggio|# viaggi} del "
                  "periodo (giorni: {giorni}): il viaggio non sa dove partire o arrivare. Scriverla con kzero casa-persona.",
                  "Scheda persona {scheda}: la persona {persona} non ha una casa scritta per {viaggi:# viaggio|# viaggi} del periodo (il primo "
                  "il {primo}; giorni: {giorni}): in quei giorni il viaggio non sa dove partire o arrivare. Scriverla con kzero casa-persona."}});
    c.push_back({Check::HomeToComplete, "K-CTR-231", A, N, "Casa da completare",
                 {"Il luogo privato {luogo} (la casa o il punto di una persona delle schede persona) ha la via ma non il civico ne' le "
                  "coordinate: completarlo con kzero indirizzo-casa.",
                  "Il luogo privato {luogo} (la casa o il punto di una persona delle schede persona) ha solo il vecchio indirizzo in un testo: "
                  "scriverlo a campi (via, civico, frazione, comune, cap, coordinate) con kzero indirizzo-casa. Il programma non lo divide mai "
                  "da solo.",
                  "Il luogo privato {luogo} (la casa o il punto di una persona delle schede persona) non ha nessun indirizzo e nessuna "
                  "coordinata: completarlo con kzero indirizzo-casa."}});
    c.push_back({Check::HomeAddressDiffers, "K-CTR-232", A, PE, "Indirizzo della scheda diverso da quello della casa",
                 {"Scheda persona {scheda}, versione {versione}: l'indirizzo scritto sulla scheda (nel file del committente o a mano) e' "
                  "diverso da quello della casa {casa}. La casa non cambia da sola: se la persona ha traslocato, kzero casa-persona; se e' sbagliata la casa, kzero "
                  "indirizzo-casa; se va bene cosi' (es. una via scritta in un altro modo), kzero indirizzo-visto."}});
    c.push_back({Check::BoardingDocumentMissing, "K-CTR-233", A, PA, "Salita fuori casa senza l'ok della famiglia",
                 {"Il punto {punto} (andata): la persona sale fuori casa senza il documento della famiglia. Il regolamento lo consiglia (o non "
                  "dice niente): scriverlo con kzero punto-persona --punto {punto}."}});
    c.push_back({Check::BoardingDocumentRequired, "K-CTR-234", A, PA, "Salita fuori casa senza il documento obbligatorio",
                 {"Il punto {punto} (andata): il regolamento {regolamento} del contratto {contratto} (scheda {scheda}) chiede il documento della "
                  "famiglia per salire fuori casa, e il punto non lo ha (il regolamento o il contratto sono cambiati dopo). Scrivere il "
                  "documento (kzero punto-persona --punto {punto}) o togliere il punto."}});
    c.push_back({Check::BoardingRuleMissing, "K-CTR-235", A, N, "Regola della salita fuori casa mancante",
                 {"Il punto {punto} (andata): il contratto {contratto} della scheda {scheda} non ha un regolamento con la regola per salire "
                  "fuori casa (salita_fuori_casa, regolamenti.json versione 6): non si sa se il documento della famiglia e' obbligatorio. "
                  "Finche' manca, il programma non rifiuta il punto."}});
    c.push_back({Check::DeliveryNeverValid, "K-CTR-236", A, PA, "Eccezione alla consegna che non vale",
                 {"L'eccezione alla consegna della persona {persona} (dal {dal} al {al}) non vale mai: nei suoi giorni la persona non scende "
                  "mai in quel luogo (all'andata scende al centro, al ritorno nel punto del giorno o a casa). Vale la consegna a un "
                  "responsabile. Si puo' togliere (kzero consegna-persona --togli).",
                  "L'eccezione alla consegna \"a casa\" della persona {persona} e' finita il {dal} (fino al {al}) per un cambio di casa: vale "
                  "per la casa del suo primo giorno, mai per una casa nuova. Dal {dal} vale la consegna a un responsabile: riscriverla con il "
                  "documento della famiglia (kzero consegna-persona)."}});
    c.push_back({Check::PersonUnionConflict, "K-CTR-237", A, N, "Persone unite con case o punti diversi",
                 {"La persona {persona} e le persone unite a lei hanno case diverse (dal {primo}): la casa e' da decidere, il programma non "
                  "sceglie. Scrivere la casa sulla persona {persona} (kzero casa-persona).",
                  "La persona {persona} e le persone unite a lei hanno punti diversi nello stesso giorno e verso (dal {primo}): il punto e' da "
                  "decidere, il programma non sceglie. Toglierne uno (kzero punto-persona --punto CODICE --togli)."}});
}

// K-034: il legame persona -> scheda servizio. Messaggi solo con i codici (schede persona, persone, schede servizio, luoghi): il legame e' un
// dato comune, uguale per ogni utente. Solo K-CTR-242 dice un dato particolare (l'accompagnatore della scheda persona): senza i dati
// particolari si conta soltanto.
void aggiungi_legami(std::vector<DefinizioneControllo>& c) {
    const Livello A = Livello::Avviso;
    const Classe N = Classe::Comune, PA = Classe::Particolare;
    const std::string chi = "Scheda persona {scheda} (persona {persona}): ";
    const std::string riscrivere = " Confermare di nuovo il legame (kzero proponi-legami, poi kzero conferma-legami o kzero lega-persona).";
    // K-038: la parte B della catena che non vale (K-CTR-238 varianti 8 ... 14, K-CTR-239 varianti 3 ... 5).
    const std::string coda_b = ": in quei giorni la catena non e' completa e la persona e' contata sulla scheda {scheda_servizio} fino al trasbordo "
                               "(andata) o dal trasbordo (ritorno). Completare di nuovo il legame (kzero proponi-legami, poi kzero conferma-legami "
                               "o kzero lega-persona).";
    c.push_back({Check::LinkNotValid, "K-CTR-238", A, N, "Legame che non vale",
                 {chi + "la scheda {scheda_servizio} del legame (versione {versione}) non gira {giorni} (calendario o interruzioni), e la persona "
                        "viaggia con la nostra ditta: in quei giorni il legame non conta." + riscrivere,
                  chi + "la scheda {scheda_servizio} del legame non ha una versione in vigore {giorni}, e la persona viaggia con la nostra ditta: "
                        "in quei giorni il legame non conta." + riscrivere,
                  chi + "il legame e' su una scheda con l'ID \"{scheda_servizio}\", che non e' nel registro delle schede (forse tolta): il legame "
                        "non conta {giorni}." + riscrivere,
                  chi + "la scheda {scheda_servizio} del legame e' sostituita dalla scheda della ditta {ditta} {giorni}: in quei giorni il "
                        "legame non conta. Il programma non lo sposta: legare la persona alla scheda della ditta." + riscrivere,
                  chi + "la salita (andata) o la discesa (ritorno) del legame sulla scheda {scheda_servizio} e' a {luogo}, che non e' piu' la "
                        "casa o il punto della persona {giorni} (trasloco o punto nuovo): il legame non conta, mai riagganciato." + riscrivere,
                  chi + "il legame sulla scheda {scheda_servizio} passa da {luogo}, che non e' piu' il luogo della scheda persona {giorni} (una "
                        "versione nuova della scheda persona): il legame non conta, mai riagganciato." + riscrivere,
                  chi + "la scheda della ditta {scheda_servizio} del legame e' fuori dai conti {giorni} (vale la scheda del committente "
                        "{committente}): in quei giorni il legame non conta." + riscrivere,
                  chi + "la scheda {scheda_servizio} del legame e' di un altro committente o di un contratto di un'altra azienda rispetto alla "
                        "scheda persona: il legame non conta {giorni}." + riscrivere,
                  // K-038: la parte B della catena (varianti 8 ... 14, come 0 ... 7 sulla scheda B; la 4 e la 5 di A sono la 12 di B).
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} (versione {versione} della scheda B) non gira "
                        "{giorni} (calendario o interruzioni)" + coda_b,
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} non ha una versione in vigore {giorni}" + coda_b,
                  chi + "la catena del legame sulla scheda {scheda_servizio} e' sulla scheda B con l'ID \"{scheda_b}\", che non e' nel registro "
                        "delle schede (forse tolta), {giorni}" + coda_b,
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} e' sostituita dalla scheda della ditta {ditta} "
                        "{giorni} (il programma non la sposta: completare con la scheda della ditta)" + coda_b,
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} passa da {luogo}, che non e' il punto di "
                        "trasbordo della scheda A o non e' piu' il luogo della scheda persona, {giorni} (mai riagganciata)" + coda_b,
                  chi + "la scheda della ditta {scheda_b}, scheda B della catena del legame sulla scheda {scheda_servizio}, e' fuori dai conti "
                        "{giorni} (vale la scheda del committente {committente})" + coda_b,
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} e' di un altro committente o di un contratto "
                        "di un'altra azienda rispetto alla scheda persona, {giorni} (se la persona prosegue con un'altra ditta, si scrive \"altra "
                        "ditta\")" + coda_b}});
    c.push_back({Check::LinkPassageChanged, "K-CTR-239", A, N, "Passaggio del legame forse cambiato tra le versioni della scheda",
                 {chi + "il legame passa da {luogo} ({volta}a volta) sulla scheda {scheda_servizio}, confermato sulla versione {confermata}, che "
                        "passa da li' {volte_prima:# volta|# volte}; la versione {versione} ci passa {volte:# volta|# volte}: forse e' un altro "
                        "passaggio. Il programma non lo riaggancia: il legame non conta {giorni}." + riscrivere,
                  chi + "il legame e' stato confermato sulla versione {confermata} della scheda {scheda_servizio}, che non c'e' piu' (tolta): i "
                        "passaggi non si riconoscono nella versione {versione}. Il legame non conta {giorni}." + riscrivere,
                  chi + "nella versione {versione} della scheda {scheda_servizio} la salita del legame non viene prima della discesa: il legame "
                        "non conta {giorni}." + riscrivere,
                  // K-038: la parte B della catena (varianti 3 ... 5, come 0 ... 2 sulla scheda B).
                  chi + "la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} passa da {luogo} ({volta}a volta), "
                        "confermata sulla versione {confermata}, che passa da li' {volte_prima:# volta|# volte}; la versione {versione} ci passa "
                        "{volte:# volta|# volte}: forse e' un altro passaggio. Il programma non lo riaggancia, {giorni}" + coda_b,
                  chi + "la catena del legame sulla scheda {scheda_servizio} e' stata confermata sulla versione {confermata} della scheda B "
                        "{scheda_b}, che non c'e' piu' (tolta): i passaggi non si riconoscono nella versione {versione}, {giorni}" + coda_b,
                  chi + "nella versione {versione} della scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} la salita "
                        "non viene prima della discesa, {giorni}" + coda_b}});
    c.push_back({Check::LinkMissing, "K-CTR-240", A, N, "Persona che viaggia con la nostra ditta senza legame",
                 {chi + "la persona viaggia con la nostra ditta {giorni}, ma non e' legata a nessuna scheda servizio: ha diritto al servizio e "
                        "non e' contata nel confronto ne' nei posti. Legarla: kzero proponi-legami, poi kzero conferma-legami o kzero "
                        "lega-persona."}});
    // K-038: cosa fare (prima: "il legame A -> B verra' con un mandato dopo").
    const std::string completare = " Completarlo con la scheda B o con un'altra ditta (kzero proponi-legami, poi kzero conferma-legami, o kzero "
                                   "lega-persona con la coda \"/ scheda b\" o \"/ altra ditta\"): finche' manca, la persona e' contata fino al "
                                   "trasbordo (andata) o dal trasbordo (ritorno).";
    c.push_back({Check::LinkToComplete, "K-CTR-241", A, N, "Legame da completare (coincidenza)",
                 {chi + "all'andata il legame sulla scheda {scheda_servizio} finisce al punto di trasbordo {luogo}, non al centro: da completare "
                        "{giorni}." + completare,
                  chi + "al ritorno il legame sulla scheda {scheda_servizio} comincia al punto di trasbordo {luogo}, non al centro: da "
                        "completare {giorni}." + completare,
                  chi + "all'andata il legame sulla scheda {scheda_servizio} finisce al punto di trasbordo {luogo}, non al centro: da completare "
                        "{giorni}. Il trasbordo e' autorizzato solo a voce: manca il documento." + completare,
                  chi + "al ritorno il legame sulla scheda {scheda_servizio} comincia al punto di trasbordo {luogo}, non al centro: da "
                        "completare {giorni}. Il trasbordo e' autorizzato solo a voce: manca il documento." + completare}});
    c.push_back({Check::LinkEscortMissing, "K-CTR-242", A, PA, "Accompagnatore mancante sulla scheda del legame",
                 {chi + "la scheda persona vuole l'accompagnatore, e la scheda {scheda_servizio} del legame non ha l'accompagnatore a bordo su "
                        "tutti i tratti della persona {giorni}. Il posto non cambia: l'accompagnatore lo conta la scheda servizio.",
                  // K-038: la scheda B della catena, sui tratti della persona (dal trasbordo al centro all'andata, dal centro al trasbordo al
                  // ritorno).
                  chi + "la scheda persona vuole l'accompagnatore, e la scheda B {scheda_b} della catena del legame sulla scheda {scheda_servizio} "
                        "non ha l'accompagnatore a bordo su tutti i tratti della persona {giorni}. Il posto non cambia: l'accompagnatore lo conta "
                        "la scheda servizio."}});
    // K-035, punto 0: un testo per verso (all'andata la casa viene prima del luogo della persona, al ritorno dopo); la ricerca era gia' giusta.
    const std::string stessa_casa = ": forse e' la stessa casa con due codici. Se e' cosi', scrivere la casa della persona con il codice della scheda "
                                    "(kzero casa-persona), poi kzero proponi-legami. Il programma non unisce mai da solo.";
    c.push_back({Check::LinkMaybeSameHome, "K-CTR-243", A, N, "Forse la stessa casa con due codici",
                 {chi + "all'andata nessuna scheda passa dalla casa {casa} e poi dal luogo della persona, ma la scheda {scheda_servizio} passa "
                        "dal luogo privato {luogo} ({volta}a volta), che non e' la casa ne' il punto di nessuno, e poi dal luogo della persona "
                        "{giorni}" + stessa_casa,
                  chi + "al ritorno nessuna scheda passa dal luogo della persona e poi dalla casa {casa}, ma la scheda {scheda_servizio} passa "
                        "dal luogo della persona e poi dal luogo privato {luogo} ({volta}a volta) {giorni}, e quel luogo non e' la casa ne' il "
                        "punto di nessuno" + stessa_casa}});
    c.push_back({Check::LinkTwoLinks, "K-CTR-244", A, N, "Due legami diversi per la stessa persona",
                 {"La persona {persona} ha due legami validi diversi ({verso}, schede persona {schede}) {giorni}: da decidere, il programma "
                  "non sceglie (nei posti la persona e' contata una volta, sui tratti di tutti e due). Togliere il legame sbagliato (kzero "
                  "lega-persona --togli)."}});
    // K-037: l'ora della scheda servizio del legame diversa dall'orario della ditta (confermato o cambiato). Comune: le due ore, il passaggio e i
    // giorni; mai dalle deroghe. Un avviso per scheda persona, scheda servizio, passaggio e coppia di ore (D4 dell'arbitro).
    const std::string ora_quando = " (il primo il {primo}; giorni: {giorni})";
    const std::string ora_rimedio = " Scegliere l'orario della ditta (kzero orario-persona), chiedere un'altra ora al committente, legare un'altra "
                                    "scheda (kzero proponi-legami) o, se va bene cosi', dare il visto sull'ora (kzero orario-visto: vale fino al "
                                    "primo cambio).";
    const std::string ora_rimedio_b = " Scegliere l'orario della ditta (kzero orario-persona), chiedere un'altra ora al committente, completare il "
                                      "legame con un'altra scheda B (kzero proponi-legami) o, se va bene cosi', dare il visto sull'ora (kzero "
                                      "orario-visto: vale fino al primo cambio).";
    c.push_back({Check::LinkTimeDifferent, "K-CTR-245", A, N, "Ora della scheda servizio diversa dall'orario della ditta",
                 {"Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} all'andata con l'ora della scheda servizio {scheda_servizio} del legame "
                  "diversa dall'orario della ditta" + ora_quando + ": al passaggio {luogo} ({volta}a volta), dove la persona scende, la scheda dice "
                  "{ora_scheda}, l'orario della ditta e' {orario_ditta}." + ora_rimedio,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} al ritorno con l'ora della scheda servizio {scheda_servizio} del legame "
                  "diversa dall'orario della ditta" + ora_quando + ": al passaggio {luogo} ({volta}a volta), dove la persona sale, la scheda dice "
                  "{ora_scheda}, l'orario della ditta e' {orario_ditta}." + ora_rimedio,
                  // K-039: con la catena, l'ora della scheda B al centro (varianti 2 andata e 3 ritorno).
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} all'andata con l'ora della scheda B {scheda_b} della catena con la scheda A "
                  "{scheda_servizio} diversa dall'orario della ditta" + ora_quando + ": al passaggio {luogo} ({volta}a volta) della scheda B, dove la "
                  "persona scende, la scheda B dice {ora_scheda}, l'orario della ditta e' {orario_ditta}." + ora_rimedio_b,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} al ritorno con l'ora della scheda B {scheda_b} della catena con la scheda A "
                  "{scheda_servizio} diversa dall'orario della ditta" + ora_quando + ": al passaggio {luogo} ({volta}a volta) della scheda B, dove la "
                  "persona sale, la scheda B dice {ora_scheda}, l'orario della ditta e' {orario_ditta}." + ora_rimedio_b}});
    // K-038: la catena A -> B. K-CTR-246: la scheda B passa dal trasbordo prima della A (all'andata parte prima che A arrivi, al ritorno arriva
    // dopo che A e' partita); le ore uguali vanno bene (nessun margine, D1 dell'arbitro). Un avviso per scheda persona, scheda A, scheda B,
    // passaggio della A al trasbordo e coppia di ore, come K-CTR-245. K-CTR-247: la catena scritta su un trasbordo autorizzato solo a voce (senza
    // il completamento lo dice K-CTR-241 varianti 2 e 3), tutti i giorni in cui il legame vale al trasbordo.
    const std::string catena_rimedio = " La persona non fa in tempo a cambiare mezzo: completare il legame con un'altra scheda B (kzero proponi-legami, "
                                       "poi kzero lega-persona) o chiedere un'altra ora al committente.";
    c.push_back({Check::LinkChainBBeforeA, "K-CTR-246", A, N, "Scheda B della catena prima della scheda A",
                 {"Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} all'andata con la scheda B {scheda_b} che parte dal trasbordo prima che "
                  "arrivi la scheda A {scheda_servizio}" + ora_quando + ": al passaggio {luogo} ({volta}a volta) la scheda A arriva alle {ora_a}, "
                  "la scheda B parte alle {ora_b}." + catena_rimedio,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} al ritorno con la scheda B {scheda_b} che arriva al trasbordo dopo che e' "
                  "partita la scheda A {scheda_servizio}" + ora_quando + ": al passaggio {luogo} ({volta}a volta) la scheda B arriva alle {ora_b}, "
                  "la scheda A parte alle {ora_a}." + catena_rimedio}});
    c.push_back({Check::LinkChainVerbal, "K-CTR-247", A, N, "Catena su un trasbordo autorizzato solo a voce",
                 {chi + "all'andata il legame sulla scheda {scheda_servizio} finisce al punto di trasbordo {luogo} e la catena e' scritta, ma il "
                        "trasbordo e' autorizzato solo a voce: manca il documento, {giorni}. Farsi dare il documento del trasbordo.",
                  chi + "al ritorno il legame sulla scheda {scheda_servizio} comincia al punto di trasbordo {luogo} e la catena e' scritta, ma il "
                        "trasbordo e' autorizzato solo a voce: manca il documento, {giorni}. Farsi dare il documento del trasbordo."}});
    // K-041: K-CTR-248, la persona aspetta sulla scheda B oltre il massimo dell'attesa al trasbordo (strettamente oltre: uguale va bene), del
    // committente (il regolamento del contratto della scheda utente, con la fonte: varianti 0 andata e 1 ritorno) o della ditta (l'azienda dello
    // stesso contratto: varianti 2 e 3). Oltre tutti e due: solo la variante del committente. Negli stessi giorni di K-CTR-246, solo con l'attesa
    // da 0 in su; mai con un'altra ditta ne' con la parte B che non vale. Raggruppato come K-CTR-246 e per il massimo superato. Comune.
    const std::string attesa_rimedio = " La persona aspetta troppo al cambio di mezzo: completare il legame con un'altra scheda B (kzero "
                                       "proponi-legami, poi kzero lega-persona) o chiedere un'altra ora al committente.";
    const std::string attesa_andata = ": al passaggio {luogo} ({volta}a volta) la scheda A arriva alle {ora_a}, la scheda B parte alle {ora_b}: la "
                                      "persona aspetta {attesa:# minuto|# minuti}, il massimo e' {limite:# minuto|# minuti}.";
    const std::string attesa_ritorno = ": al passaggio {luogo} ({volta}a volta) la scheda B arriva alle {ora_b}, la scheda A parte alle {ora_a}: la "
                                       "persona aspetta {attesa:# minuto|# minuti}, il massimo e' {limite:# minuto|# minuti}.";
    c.push_back({Check::LinkChainWaitOver, "K-CTR-248", A, N, "Attesa al trasbordo oltre il massimo",
                 {"Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} all'andata con l'attesa al trasbordo oltre il massimo del regolamento "
                  "{regolamento} ({fonte}), sulla catena con la scheda A {scheda_servizio} e la scheda B {scheda_b}" + ora_quando + attesa_andata +
                      attesa_rimedio,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} al ritorno con l'attesa al trasbordo oltre il massimo del regolamento "
                  "{regolamento} ({fonte}), sulla catena con la scheda A {scheda_servizio} e la scheda B {scheda_b}" + ora_quando + attesa_ritorno +
                      attesa_rimedio,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} all'andata con l'attesa al trasbordo oltre il massimo della ditta "
                  "{azienda}, sulla catena con la scheda A {scheda_servizio} e la scheda B {scheda_b}" + ora_quando + attesa_andata + attesa_rimedio,
                  "Scheda persona {scheda}: {viaggi:# viaggio|# viaggi} al ritorno con l'attesa al trasbordo oltre il massimo della ditta "
                  "{azienda}, sulla catena con la scheda A {scheda_servizio} e la scheda B {scheda_b}" + ora_quando + attesa_ritorno +
                      attesa_rimedio}});
    // K-043: K-CTR-249, il numero dei disabili della scheda servizio (la voce "Disabili:") contro le persone delle schede utente legate
    // (src/nucleo/numero_disabili.hpp): variante 0, il numero e' piu' delle persone legate in tutto il periodo (TUTTE); variante 1, e' meno di
    // quelle legate nello stesso periodo (INSIEME), anche 0, dal primo giorno. Un avviso per versione, mai i codici delle persone. Rivela un
    // dato particolare (il numero) e richiede i dati particolari, come K-CTR-177.
    c.push_back({Check::DisabledCountMismatch, "K-CTR-249", A, PA, "Numero dei disabili della scheda che non torna con le schede utente legate",
                 {"Scheda {scheda} (versione {versione}): la scheda scrive {disabili:# disabile|# disabili} a bordo, ma nelle schede utente "
                  "K-Zero {persone:=non trova nessuna persona legata|trova # persona legata|trova # persone legate} a questa versione, in tutto "
                  "il periodo: forse manca un legame o una scheda utente.",
                  "Scheda {scheda} (versione {versione}): dal {data} K-Zero trova {insieme:# persona legata|# persone legate} alla scheda "
                  "nello stesso periodo, la scheda ne scrive {disabili}: forse la scheda e' vecchia o un legame e' sbagliato."}});
    // K-044: K-CTR-250, il mezzo di una versione di scheda servizio contro i limiti dei luoghi delle sue righe (src/nucleo/limiti_luoghi.hpp).
    // Varianti 0 e 1 non passa, 2 e 3 non si sa (mancano solo misure del mezzo); 1 e 3 per un luogo privato porta a porta, sempre con il
    // punto di salita (mai secondo chi ci abita). Comune: codici, misure, cause e giorni; mai le note o l'indirizzo.
    const std::string mezzo_e_luogo = "il mezzo {mezzo}{scelto:=|, scelto per il giro,} ";
    const std::string passano = " {passano:=Nessun mezzo dell'azienda con le misure scritte passa|Mezzi dell'azienda che passano: }{mezzi}"
                                "{altri:=| e un altro| e altri #}{passano:=| (i posti, la pedana e i turni non sono guardati)}.";
    const std::string non_passa = "Scheda {scheda} (versione {versione}): " + mezzo_e_luogo + "non passa nel luogo {luogo}, {giorni}: {limiti}. Serve "
                                  "un mezzo adatto";
    const std::string non_si_sa = "Scheda {scheda} (versione {versione}): non si sa se " + mezzo_e_luogo + "passa nel luogo {luogo}, {giorni}: {limiti}. "
                                  "Scrivere la misura in mezzi.json, oppure un mezzo adatto";
    const std::string punto = ", o un punto di salita diverso (kzero assegna-punto o kzero punto-persona)";
    c.push_back({Check::VehicleOverPlaceLimits, "K-CTR-250", A, N, "Mezzo della scheda che non passa in un luogo",
                 {non_passa + "." + passano, non_passa + punto + "." + passano, non_si_sa + "." + passano, non_si_sa + punto + "." + passano}});
}

// K-028: i posti liberi per giro (kzero controlla e kzero posti-liberi) e i dati di giri.json. Tutti dati comuni (schede, mezzi, numeri,
// codici degli utenti), tranne la scheda attrezzata (K-CTR-199: dato particolare). Il programma non sceglie mai una strada e non cambia
// mai la scheda: le scelte le scrive una persona (kzero scelta-giro).
// K-029: le schede della ditta (schede_ditta.json): i conti, il legame, la scelta tra due schede legate. Tutti dati comuni.
void aggiungi_schede_ditta(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune;
    const std::string sd = "Scheda della ditta {scheda}";
    const std::string comandi = " Il file lo scrivono i comandi (kzero nuova-scheda-ditta e gli altri): va rimesso com'era.";
    c.push_back({Check::CompanyCardsToDecide, "K-CTR-201", A, N, "Schede legate negli stessi giorni: da decidere",
                 {"La scheda della ditta {scheda} prende il posto della scheda del committente {committente}, ma la versione {versione} di "
                  "{committente}, che nessuna scelta conosceva (letta dopo), vale anche dal {dal} al {al}: conta {scheda}, gia' in vigore; la "
                  "versione {versione} di {committente} resta fuori dai conti finche' una persona non sceglie quale vale (kzero quale-vale). "
                  "Mai contate tutte e due, mai una scelta automatica.",
                  "Per la scheda della ditta {scheda} e' stato scelto che valga la scheda del committente {committente}, ma dal {dal} al {al} "
                  "{committente} resta fuori dai conti: ne prende ancora il posto la scheda della ditta {altra}. In quei giorni non conta ne' "
                  "{scheda} ne' {committente}: va visto a mano."}});
    c.push_back({Check::CompanyCardsInvalid, "K-CTR-202", E, N, "Schede della ditta incoerenti",
                 {sd + " (versione {versione}): un passaggio di stato non ammesso, o la versione non comincia in bozza." + comandi,
                  sd + " (versione {versione}): la data di uno stato e' prima di quella dello stato di prima." + comandi,
                  sd + " (versione {versione}): accettata senza il giorno da cui vale dentro il suo periodo, o con i giorni in cui conta fuori "
                       "dal periodo della scheda; oppure non accettata, con dei giorni in cui conta." + comandi,
                  sd + ": piu' di una versione aperta (in bozza o mandata); ce ne puo' essere una sola." + comandi,
                  sd + ": la versione {versione}, accettata, conta in giorni in cui conta anche un'altra versione accettata." + comandi,
                  sd + ": il legame con la scheda \"{id}\" non e' ammesso (un'altra scheda della ditta, un altro committente, un'altra "
                       "azienda o l'altro verso)." + comandi,
                  sd + ": il codice e' anche l'ID di una scheda del committente: non si saprebbe di quale scheda si parla nei punti e nei giri.",
                  sd + ": il codice non e' nella forma SD-000001, o e' oltre l'ultimo numero dato (ultimo_numero)." + comandi,
                  sd + " (versione {versione}): la scheda non torna (le regole della lettura delle schede: orari, persone a bordo, "
                       "accompagnatore, scuole, periodo, date, interruzioni)." + comandi}});
    c.push_back({Check::CompanyCardMaybeLink, "K-CTR-203", A, N, "Forse da legare",
                 {"La scheda della ditta {scheda} e' copiata dalla scheda del committente {committente} e conta negli stessi giorni (dal "
                  "{dal} al {al}) senza un legame: e' un giro in piu', contano tutte e due. Se deve prenderne il posto: kzero "
                  "lega-scheda-ditta. Il programma non lega mai da solo."}});
    c.push_back({Check::CompanyCardLinkVoid, "K-CTR-204", A, N, "Legame che non toglie niente",
                 {"La scheda della ditta {scheda} ha il legame con la scheda \"{id}\", che non e' nel registro delle schede del committente "
                  "(forse tolta): non toglie niente dai conti."}});
}

// K-045: il registro delle linee (linee.json). Tutto comune. Mai il tipo di un servizio (K-017): nemmeno quando e' cambiato a mano.
void aggiungi_linee(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune;
    const std::string corsa = "Corsa di linea {corsa} (versione {versione}): ", dev = "Corsa di linea {corsa}: la deviazione {deviazione}";
    const std::string comandi = " Il file lo scrivono i comandi (kzero linee, kzero nuova-linea e gli altri): va rimesso com'era.";
    c.push_back({Check::LineElementChanged, "K-CTR-251", A, N, "Elemento di una linea diverso dal registro",
                 {"{di}: {cosa} {codice} non e' piu' come nel registro delle linee: e' diverso il campo \"{campo}\". Il registro (linee.json) "
                  "e' la fonte: le modifiche si fanno con i comandi (kzero cambia-corsa-linea, correggi-corsa-linea, correggi-linea).",
                  "{di}: {cosa} {codice} non c'e' nel pacchetto. Il registro (linee.json) e' la fonte: rimettere l'elemento com'era.",
                  "{di}: nel gruppo di servizi {lotto} (gruppi_servizi.json) manca il servizio {codice}, che nel registro e' di quel lotto.",
                  "{di}: il gruppo di servizi {lotto} (gruppi_servizi.json) non e' quello del lotto nel registro: e' diverso il campo "
                  "\"{campo}\".",
                  "{di}: gira due volte {giorni}, per quello che e' scritto a mano {quanti:=|nel calendario|nei calendari} {calendari}. In un giorno la corsa fa un percorso solo: rimettere il "
                  "calendario com'era, o portare quei giorni nel registro con i comandi delle linee."}});
    c.push_back({Check::LineVersionWithoutDays, "K-CTR-252", A, N, "Versione di una corsa di linea senza nessun giorno",
                 {corsa + "vale dal {dal} al {al}, tutto dentro il periodo del pacchetto, ma non gira in nessun giorno: i giorni della settimana "
                          "e il calendario di base {calendario} non danno nessun giorno in quel periodo."}});
    c.push_back({Check::LineVersionOutsideContract, "K-CTR-253", A, N, "Corsa di linea fuori dalle date del contratto",
                 {corsa + "vale dal {dal} al {al}, ma il contratto {contratto} vale {periodo}: la versione e' fuori dalle date del "
                          "contratto, tutta o in parte."}});
    const std::string pezzi = "{motivo:=|c'e' solo uno tra \"da\" e \"a\"|una linea non ha il suo pezzo|la corsa non passa da li'|la corsa ci "
                              "passa piu' volte: serve la volta|il confine di un pezzo e' un transito|un pezzo finisce prima di cominciare|due "
                              "pezzi hanno lo stesso tratto|un tratto non e' in nessun pezzo|la stessa linea c'e' due volte}{dove}";
    const std::string contenuto = "{motivo:=|il periodo e' rovesciato|meno di due fermate|un orario torna indietro|una partenza e' prima "
                                  "dell'arrivo|la prima o l'ultima fermata e' un transito|un transito ha la partenza|due righe di fila nello "
                                  "stesso luogo|la prima fermata ha dei km (i km sono dalla fermata prima)|un luogo non c'e'|una fermata e' in un "
                                  "luogo privato|il calendario di base non c'e'|il calendario di base e' fatto dal registro delle linee, o ci "
                                  "arriva|nessun giorno della settimana|una linea non c'e'|i pezzi non tornano|le linee sono di contratti di "
                                  "aziende diverse|una coincidenza e' dove la corsa non passa|la corsa parte prima dell'arrivo di una coincidenza "
                                  "da aspettare|la corsa arriva dopo la partenza di una coincidenza da garantire}{dove}";
    c.push_back({Check::LineRegisterInvalid, "K-CTR-254", E, N, "Registro delle linee incoerente",
                 {corsa + "vale negli stessi giorni della versione {altra} (dal {dal} al {al}): le versioni di una corsa non si sovrappongono." + comandi,
                  corsa + "comincia il {dal} e finisce il {al}, prima di cominciare." + comandi,
                  corsa + "i pezzi delle linee non tornano: " + pezzi + ". Ogni tratto della corsa sta in un pezzo, e in uno solo." + comandi,
                  corsa + "la linea {linea} non c'e' nel registro." + comandi,
                  "Linea {linea}: il lotto {lotto} non c'e' nel registro (linee.json, lotti)." + comandi,
                  "Linea {linea}: ha il contratto {contratto}, ma il suo lotto {lotto} ha il contratto {contratto_lotto}." + comandi,
                  corsa + "vale fino al {al}, ma la linea {linea} finisce il {fine}: dal giorno della fine nessuna corsa la fa." + comandi,
                  "Il codice {codice} non e' nella forma del registro delle linee, o e' oltre l'ultimo numero dato ({ultimo}): potrebbe essere "
                  "dato a un'altra." + comandi,
                  corsa + "il contenuto non torna: " + contenuto + "." + comandi,
                  corsa + "c'e' un'altra versione con lo stesso numero." + comandi,
                  // K-046: i cambi temporanei.
                  dev + " e' della versione {versione}, che la corsa non ha." + comandi,
                  "Corsa di linea {corsa}: {cosa:=una deviazione|un'interruzione} comincia il {dal} e finisce il {al}, prima di cominciare." + comandi,
                  dev + " e la deviazione {altra} prendono tutte e due il {giorno}: un giorno e' di una deviazione sola." + comandi,
                  dev + " ha scritto un giorno della settimana che la sua versione {versione} non ha." + comandi,
                  dev + " non fa le stesse linee della sua versione {versione}: una deviazione cambia i pezzi, mai le linee." + comandi,
                  dev + ": i pezzi delle linee non tornano: " + pezzi + ". Ogni tratto della corsa sta in un pezzo, e in uno solo." + comandi,
                  dev + ": il contenuto non torna: " + contenuto + "." + comandi,
                  dev + ": c'e' un'altra deviazione con lo stesso numero." + comandi,
                  "Corsa di linea {corsa}: le interruzioni che cominciano il {dal} e il {altra} si sovrappongono." + comandi,
                  "Corsa di linea {corsa}: la data aggiunta del {giorno} e' dentro l'interruzione che comincia il {dal}: di quel giorno vale una cosa sola." + comandi,
                  dev + " comincia il {dal}, fuori dal periodo della sua versione {versione} (dal {versione_dal} al {versione_al})." + comandi,
                  "Corsa di linea {corsa}: la data aggiunta del {giorno} e' scritta due volte." + comandi}});
    const std::string chiudere = " Il programma non usa l'orologio: resta finche' non la si chiude (kzero ";
    c.push_back({Check::LineTemporaryOpen, "K-CTR-255", A, N, "Cambio temporaneo di una corsa di linea ancora aperto",
                 {dev + " (versione {versione}) e' aperta: comincia il {dal} e adesso vale fino al {al}, la fine della versione{niente:=|, ma adesso in quei giorni la "
                        "corsa non gira mai}." + chiudere + "chiudi-deviazione).",
                  "Corsa di linea {corsa}: l'interruzione che comincia il {dal} e' aperta: adesso ferma la corsa fino al {al}, la fine della sua ultima versione." + chiudere +
                      "chiudi-interruzione).",
                  "Corsa di linea {corsa}: l'interruzione che comincia il {dal} e' aperta, ma adesso non ferma nessun giorno: da allora la corsa non gira. Fermerebbe anche una "
                  "versione scritta dopo." + chiudere + "chiudi-interruzione)."}});
}

// K-047: la storia dei turni.
void aggiungi_storia_dei_turni(std::vector<DefinizioneControllo>& c) {
    const std::string comandi = " Il file e' stato cambiato a mano: rimetterlo com'era, e usare i comandi (kzero cambia-turno, correggi-turno, togli-turno).";
    const std::string rimedio = " Se il mezzo ci va, scriverlo: un'attivita' che usa il mezzo (es. un viaggio a vuoto) da {da} a {a}, con i km a vuoto. A piedi, o con un'altra auto, il mezzo resta "
                                "dov'era.";
    c.push_back({Check::ShiftVehicleJump, "K-CTR-256", Livello::Avviso, Classe::Comune, "Il mezzo non e' dove comincia la corsa o l'attivita' dopo",
                 {"Nel turno {turno} il mezzo e' a {da}, {dopo}, ma {prima} comincia a {a}{distanza}, {giorni}." + rimedio,
                  "Nel turno {turno} alla fine il mezzo e' a {da}, {dopo}, ma il turno finisce a {a}{distanza}, {giorni}." + rimedio,
                  "Il turno {altro} lascia il mezzo a {da}, {dopo}, ma nel turno {turno}, che lo prende dopo, {prima} comincia a {a}{distanza}, {giorni}." + rimedio}});
    // K-048: le corse annullate.
    const std::string annullata = "Nel turno {turno} {cosa} e' annullata, ";
    c.push_back({Check::LineUnconfirmed, "K-CTR-258", Livello::Avviso, Classe::Comune, "Corsa di linea annullata senza la conferma scritta",
                 {"Corsa di linea {corsa}: l'interruzione che comincia il {dal} ({motivo}) non dice chi l'ha confermata. La corsa delle {ora} risulta annullata {giorni}, ma chi la fa si presenta comunque. "
                  "Se e' confermata: kzero correggi-interruzione --corse {codice} --dal {dal}, con le righe \"confermata da\" e \"confermata il\"."}});
    c.push_back({Check::CancelledOverlap, "K-CTR-259", Livello::Avviso, Classe::Comune, "Se la corsa annullata torna, il suo posto e' occupato",
                 {annullata + "e alla stessa ora c'e' {altra}, {giorni}: se la corsa torna, chi fa il turno e' occupato.",
                  annullata + "e intanto {persona} e' nel turno {altro}, {giorni}: se la corsa torna, chi la fa e' occupato.",
                  annullata + "e intanto il mezzo {mezzo} e' nel turno {altro}, {giorni}: se la corsa torna, il mezzo e' occupato.",
                  annullata + "e a quell'ora {persona} {perche}, {giorni}: se la corsa torna, chi la fa non c'e'.",
                  annullata + "e a quell'ora il mezzo {mezzo} e' in fermo ({tipo}), {giorni}: se la corsa torna, il mezzo non c'e'."},
                 {{3, Classe::Personale}},
                 {{3, annullata + "e a quell'ora chi fa il turno non c'e' (il motivo e' un dato personale: --includi-dati-personali), {giorni}: se la corsa torna, nessuno la fa."}}});
    c.push_back({Check::LineToReorganize, "K-CTR-260", Livello::Avviso, Classe::Comune, "Corsa di linea da riorganizzare: si deve fare e nessuno la fa",
                 {"DA RIORGANIZZARE: la corsa di linea {corsa} delle {ora} si deve fare e nessuno la fa, {giorni}. Era annullata ({motivo}); quando si e' provato a rimetterla, in "
                  "quei giorni il suo posto era occupato. Per rimetterla: kzero togli-interruzione --corse {codice} --dal {dal}. Se adesso il posto e' libero il comando la rimette; se no dice i passi."}});
    c.push_back({Check::ShiftConditionInvalid, "K-CTR-261", Livello::Errore, Classe::Comune, "Un'attivita' del turno vale con una corsa che non c'entra",
                 {"Turno {turno}, versione {versione}: un'attivita' ha in \"vale_con\" o \"non_vale_con\" la corsa {corsa}, ma in quella versione non c'e' ne' lei ne' un'altra versione o deviazione della stessa "
                  "corsa di linea. Toglierla dalla condizione, o mettere la corsa nel turno (kzero correggi-turno).",
                  "Turno {turno}, versione {versione}: un'attivita' ha in \"vale_con\" o \"non_vale_con\" la corsa {corsa}, che non e' di una linea del registro. Una condizione guarda di chi e' il giorno, e "
                  "questo si sa solo per le corse di linea: per le altre c'e' \"calendario\"."}});
    c.push_back({Check::ShiftVersionsInvalid, "K-CTR-257", Livello::Errore, Classe::Comune, "La storia di un turno non torna",
                 {"Turno {turno}: le versioni {versione} e {altra} valgono tutte e due {giorni}. Un giorno e' di una versione sola." + comandi,
                  "Turno {turno}, versione {versione}: un periodo comincia il {dal} e finisce il {al}, prima di cominciare." + comandi,
                  "Turno {turno}: il numero {versione} e' di due versioni. Un numero e' di una versione sola, anche dopo che e' stata tolta." + comandi,
                  "Turno {turno}, versione {versione}: un'attivita' serve alla corsa {corsa}, che in quella versione non c'e'. Togliere la corsa da \"serve_a\", o metterla nel turno.",
                  "Turno {turno}, versione {versione}: due dei suoi periodi hanno dei giorni in comune. Ogni giorno sta in un periodo solo." + comandi,
                  "Turno {turno}, versione {versione}: e' scritto che e' nata dalla versione {madre}, che non c'e' o e' venuta dopo." + comandi}});
}

void aggiungi_posti(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PA = Classe::Particolare;
    const std::string giro = "Scheda {scheda} (versione {versione}), {giro}o giro ({partenza}-{arrivo}): ";
    const std::string limite = "{livello:=limite del giro|limite del servizio |limite del mezzo|i posti del mezzo}{servizio}";
    const std::string mezzo = "i posti del mezzo {mezzo}: {posti} a sedere{in_piedi:=| e # in piedi ammessi}";
    const std::string mezzi = "un mezzo piu' grande ({n_mezzi:=nessun mezzo dell'azienda ha abbastanza posti|mezzi dell'azienda con "
                              "abbastanza posti: }{mezzi}; la disponibilita' nei turni, la pedana, gli usi e i vincoli non sono controllati)";
    const std::string deciso = " Deciso ({riferimento}, {data_scelta}): {strada:=un secondo giro|un mezzo piu' grande|per ora salgono tutti}"
                               "{con_mezzo:=|, il mezzo }{mezzo_scelto}.";
    const std::string scegliere = " La scelta la scrive una persona (kzero scelta-giro): il programma non sceglie e non cambia la scheda.";
    c.push_back({Check::SeatsGiriOdd, "K-CTR-191", A, N, "Giri della scheda che non si riconoscono",
                 {"Scheda {scheda} (versione {versione}): i numeri della scheda non tornano (a bordo andrebbe sotto 0, o alla fine "
                  "resterebbe qualcuno a bordo): per i posti la scheda e' un giro solo, con a bordo i Totali alunni ({totali}). Il "
                  "programma non inventa giri: controllare la scheda.",
                  "Scheda {scheda} (versione {versione}): il {giro}o giro ({partenza}-{arrivo}) ha salite di alunni e nessuno scarico a una "
                  "scuola della scheda (e non e' una coincidenza): chi sale li' scende altrove. Il giro si conta lo stesso, con i suoi numeri."}});
    c.push_back({Check::SeatsNotComputable, "K-CTR-192", A, N, "Posti del giro non calcolabili",
                 {"Scheda {scheda} (versione {versione}): il mezzo della scheda non e' scritto, quindi i posti liberi dei suoi giri non si "
                  "possono calcolare (il programma non inventa i posti). Chi e' a bordo si vede lo stesso (kzero posti-liberi).",
                  "Scheda {scheda} (versione {versione}): il mezzo scritto \"{targa}\" non e' riconosciuto (K-CTR-180): i posti liberi dei "
                  "suoi giri non si possono calcolare. Chi e' a bordo si vede lo stesso (kzero posti-liberi).",
                  "Scheda {scheda} (versione {versione}): il mezzo della scheda ({codice}, \"{targa}\") non c'e' piu' nel pacchetto: i posti "
                  "liberi dei suoi giri non si possono calcolare."}});
    c.push_back({Check::SeatsMaybeIncomplete, "K-CTR-193", A, N, "A bordo forse incompleto",
                 {"Scheda {scheda} (versione {versione}), {giro}o giro: le schede {schede} della stessa azienda girano negli stessi orari, "
                  "ma il loro mezzo non e' riconosciuto: non si sa se sono sullo stesso mezzo, quindi a bordo forse ci sono piu' persone, "
                  "{giorni}. Scrivere o correggere la targa di quelle schede (e rileggere il file)."}});
    c.push_back({Check::SeatsToDecide, "K-CTR-194", A, N, "Attivi oltre il limite dei posti: da decidere",
                 {giro + "a bordo {a_bordo} con diritto (il conto piu' prudente tra la scheda e i punti), oltre il " + limite + " ({capienza}), "
                  "entro " + mezzo + ", {giorni}. Da decidere: un secondo giro; " + mezzi + "; oppure per ora salgono tutti." + scegliere,
                  giro + "a bordo {a_bordo} con diritto (il conto piu' prudente tra la scheda e i punti), oltre il " + limite + " ({capienza}), "
                  "entro " + mezzo + ", {giorni}." + deciso}});
    c.push_back({Check::SeatsSerious, "K-CTR-195", A, N, "Oltre i posti del mezzo: grave",
                 {giro + "grave: a bordo {a_bordo} con diritto (il conto piu' prudente tra la scheda e i punti), oltre " + mezzo + ", {giorni}. "
                  "Le strade: un secondo giro, oppure " + mezzi + ". \"Per ora salgono tutti\" non e' ammessa oltre i posti del mezzo." + scegliere,
                  giro + "grave: a bordo {a_bordo} con diritto (il conto piu' prudente tra la scheda e i punti), oltre " + mezzo + ", {giorni}." + deciso,
                  giro + "grave: a bordo {a_bordo} con diritto (il conto piu' prudente tra la scheda e i punti), oltre " + mezzo + ", {giorni}. La "
                  "scelta scritta \"per ora salgono tutti\" ({riferimento}, {data_scelta}) non vale oltre i posti del mezzo. Le strade: un secondo "
                  "giro, oppure " + mezzi + "." + scegliere}});
    const std::string avanzi = giro + "con i sospesi sbloccati e le doppie tratte a bordo ci sono {tutti} persone, {oltre} oltre il " + limite +
                               " ({capienza}); chi ha diritto ({a_bordo}) ci sta, {giorni}.";
    c.push_back({Check::SeatsExtraOverLimit, "K-CTR-196", A, N, "Sbloccati o doppie oltre il limite: salgono solo sugli avanzi",
                 {avanzi + " Sbloccati e doppie salgono solo sugli avanzi: {n_utenti:=nessuno con il punto|}{utenti} (il programma non sceglie "
                           "chi). Da decidere come per gli attivi oltre il limite, oppure il committente toglie uno sblocco." + scegliere,
                  avanzi + deciso}});
    c.push_back({Check::GiriDataInvalid, "K-CTR-197", E, N, "Limiti e scelte dei giri incoerenti",
                 {"Il limite dei posti del mezzo {mezzo} ({limite}) e' sopra i suoi posti ({posti} a sedere e {in_piedi} in piedi): il limite "
                  "non puo' superare i posti del mezzo.",
                  "Due {cosa:=limiti dei posti per la stessa cosa (lo stesso mezzo, servizio o giro)|scelte per lo stesso giro} hanno periodi "
                  "che si sovrappongono: un giorno vale per una voce sola (chiuderne una con --fino-al, o toglierla con --togli).",
                  "{cosa:=Il limite|La scelta} di un giro dice il giro {giro} di una versione con {giri:# giro|# giri}: quel giro non c'e'.",
                  "La scelta di un giro ha il mezzo {mezzo}, ma la strada non e' \"mezzo piu' grande\": il mezzo si scrive solo con quella strada.",
                  "La scelta di un giro ha il mezzo {mezzo}, che non e' dell'azienda {azienda} del contratto della scheda ne' in prestito a lei.",
                  "Il limite dei posti ({limite}) e' sopra i posti del mezzo {mezzo} della scheda {scheda} ({posti} a sedere e {in_piedi} in "
                  "piedi): il limite non puo' superare i posti del mezzo.",
                  "La scelta di un giro ha il mezzo {mezzo}, che e' un mezzo ipotetico (non ancora in flotta)."}});
    c.push_back({Check::GiriRefNotValid, "K-CTR-198", A, N, "Limite o scelta di un giro che in una versione non vale",
                 {"{cosa:=Il limite|La scelta} del giro {giro} della scheda {scheda} e' stato scritto sulla versione {scritta}, con "
                  "{giri_prima:# giro|# giri}; la versione {versione} ha {giri:# giro|# giri}: forse e' un altro giro. Il programma non lo "
                  "riaggancia: in quella versione non vale. Riscriverlo per la versione nuova (kzero limite-posti o kzero scelta-giro).",
                  "{cosa:=Il limite|La scelta} del giro {giro} e' su una scheda con l'ID \"{id}\", che non e' nel registro delle schede "
                  "(forse tolta): non vale."}});
    c.push_back({Check::SeatsWheelchairs, "K-CTR-199", A, PA, "Scheda attrezzata: le carrozzine non sono contate nei posti",
                 {"Scheda {scheda} (versione {versione}): e' attrezzata (serve la pedana): i posti a sedere persi per le carrozzine non sono "
                  "contati nei posti liberi (arriveranno con le schede persona), quindi i posti liberi veri possono essere meno.",
                  "Scheda {scheda} (versione {versione}): la persona legata {persona} (scheda persona {scheda_persona}) ha la scheda attrezzata "
                  "(carrozzina): e' contata come un posto, i posti a sedere persi per la carrozzina no, quindi i posti liberi veri possono "
                  "essere meno."}});
    c.push_back({Check::SeatsCoincidence, "K-CTR-200", A, N, "Coincidenza non contata sulla scheda che prosegue",
                 // K-042 (D1): i numeri restano quelli scritti sulle schede; "di cui" dice quante persone della catena sono gia' contate
                 // sulla B dal loro legame (arrivano: dalle schede A nominate; contati: da qualunque A). Con 0 nessuna frase.
                 {"Scheda {scheda} (versione {versione}): al punto di trasbordo {luogo} (alle {orario}) {arrivano:arriva # persona|arrivano # persone} "
                  "dalle schede {schede} (coincidenza){legate_arrivano:=|, di cui # contata dal suo legame|, di cui # contate dal loro legame}, e "
                  "sulla scheda li' ne salgono {contati}{legate_contati:=|, di cui # contata dal suo legame|, di cui # contate dal loro legame}: "
                  "{mancano:quella che manca e' contata|le # che mancano sono contate} a bordo dal trasbordo alla fine della scheda, tra le altre "
                  "schede, {giorni}. Il programma non corregge la scheda.",
                  "Scheda {scheda} (versione {versione}): al punto di trasbordo {luogo} (alle {orario}) {arrivano:prosegue # persona|proseguono # "
                  "persone} con le schede {schede} (coincidenza){legate_arrivano:=|, di cui # contata dal suo legame|, di cui # contate dal loro "
                  "legame}, e sulla scheda li' ne scendono {contati}{legate_contati:=|, di cui # contata dal suo legame|, di cui # contate dal "
                  "loro legame}: {mancano:quella che manca e' contata|le # che mancano sono contate} a bordo dall'inizio della scheda al "
                  "trasbordo, tra le altre schede, {giorni}. Il programma non corregge la scheda.",
                  "Scheda {scheda} (versione {versione}): {numero:# persona prosegue|# persone proseguono} al punto di trasbordo {luogo} (alle "
                  "{orario}) {verso:=verso la scuola|dalla scuola} {scuola}, ma nessun'altra scheda passa da li' {verso:=dopo|prima} quel giorno: "
                  "a bordo di chi prosegue forse mancano, {giorni}. Va visto a mano."}});
}

// K-019: l'elenco utenti del committente. Sui dati (kzero controlla) e sulle righe del file letto (kzero leggi-elenco).
void aggiungi_elenco(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PE = Classe::Personale;
    c.push_back({Check::ListProfileInvalid, "K-CTR-139", E, N, "Profilo di lettura ambiguo o incoerente",
                 {"Nel profilo {profilo} la sigla di tratta \"{parola}\" c'e' due volte: non si saprebbe quale tratta vuol dire.",
                  "Nel profilo {profilo} il giorno \"{parola}\" c'e' due volte (la stessa sigla, o due sigle per lo stesso giorno).",
                  "Nel profilo {profilo} la sigla di periodo \"{parola}\" c'e' due volte.",
                  "Nel profilo {profilo} il periodo \"{parola}\" vuol dire la tratta \"{tratta}\", che il profilo non ha.",
                  "Nel profilo {profilo} il titolo di colonna \"{parola}\" vale per due campi: non si saprebbe quale colonna leggere.",
                  "Nel profilo {profilo} la parola \"{parola}\" vuol dire sia attivo sia sospeso.",
                  "Nel profilo {profilo} la ditta \"{parola}\" c'e' due volte.",
                  "Nel profilo {profilo} la sigla \"{parola}\" e' sia di un periodo sia di un giorno: negli orari per giorno non si "
                  "saprebbe cosa vuol dire."}});
    c.push_back({Check::ListInvalid, "K-CTR-140", E, N, "Elenco utenti incoerente con il suo profilo",
                 {"L'elenco del committente {committente} dice il profilo {profilo}, che e' di un altro committente.",
                  "L'utente {utente} ha la tratta \"{tratta}\", che il profilo del suo elenco non ha.",
                  "L'utente {utente} ha un orario del periodo \"{periodo}\", che il profilo del suo elenco non ha.",
                  "L'utente {utente} ha la tratta \"{tratta}\" due volte.",
                  "L'utente {utente} ha due modifiche a mano della colonna degli orari \"{colonna}\" (K-020): ce ne puo' essere una "
                  "sola per colonna.",
                  // K-027: i punti, i periodi in cui non frequenta e gli sblocchi per giorni.
                  "L'utente {utente} ha un punto, o un periodo in cui non frequenta, della tratta \"{tratta}\", che il profilo del suo elenco "
                  "non ha.",
                  "L'utente {utente} ha due volte i punti della tratta \"{tratta}\": la storia dei punti e' una sola per tratta.",
                  "L'utente {utente}, tratta \"{tratta}\": nella storia dei punti la voce dal {dal} non viene dopo quella di prima (le voci "
                  "che contano hanno dal tutti diversi e in ordine). La storia la scrivono kzero assegna-punto e kzero conferma-punti.",
                  "L'utente {utente} ha due sblocchi della tratta \"{tratta}\" che valgono in uno stesso giorno: per cambiare uno sblocco, "
                  "prima chiuderlo (kzero sblocco --fino-al) o toglierlo.",
                  "L'utente {utente} ha due periodi in cui non frequenta che si sovrappongono (per una stessa tratta).",
                  "L'utente {utente}, tratta \"{tratta}\": nella voce dal {dal} due regole hanno lo stesso passaggio negli stessi giorni (il "
                  "punto si conterebbe due volte)."}});
    c.push_back({Check::ListUserCodeClash, "K-CTR-141", E, N, "Codice di un utente dell'elenco usato da un altro elemento",
                 {"Il codice dell'utente {utente} dell'elenco e' anche il codice di un altro elemento del pacchetto: i codici degli "
                  "utenti dell'elenco sono unici in tutto il pacchetto (li da' kzero leggi-elenco). Cambiare il codice dell'altro "
                  "elemento."}});
    c.push_back({Check::ListHomonymsInList, "K-CTR-142", E, PE, "Due utenti con lo stesso nome nella stessa scuola",
                 {"Gli utenti {utente} e {altro} dello stesso elenco hanno lo stesso nome nella stessa scuola ({scuola}): una lettura "
                  "del file non saprebbe quale dei due e' quello di una riga. Correggere l'elenco (es. il nome com'e' nel file).",
                  "Gli utenti {utente} e {altro} dello stesso elenco hanno lo stesso nome nella stessa scuola ({scuola}), contando il "
                  "nome o la scuola di prima di una correzione a mano (con cui la lettura ritrova l'utente): una lettura del file non "
                  "saprebbe quale dei due e' quello di una riga. Correggere l'elenco (kzero cambia-in-elenco)."},
                 {},
                 {{0, "Due utenti dello stesso elenco hanno lo stesso nome nella stessa scuola ({scuola}): una lettura del file non "
                      "saprebbe quale dei due e' quello di una riga (quali: --includi-dati-personali)."},
                  {1, "Due utenti dello stesso elenco hanno lo stesso nome nella stessa scuola ({scuola}), contando il nome o la scuola "
                      "di prima di una correzione a mano: una lettura del file non saprebbe quale dei due e' quello di una riga (quali: "
                      "--includi-dati-personali)."}}});
    c.push_back({Check::ListOutboundWithoutReturn, "K-CTR-143", A, N, "Andata senza ritorno in un giorno",
                 {"L'utente {utente} ha l'andata ma nessun ritorno di {giorno} in {giorni} giorni, dal {dal} al {al}: controllare gli "
                  "orari del file (se e' giusto cosi', non serve fare niente)."}});
    c.push_back({Check::ListTimesOverlap, "K-CTR-144", A, N, "Due orari dello stesso giorno con date che si sovrappongono",
                 {"L'utente {utente} ha di {giorno} due orari della tratta \"{tratta}\" con date che si sovrappongono (dal {dal} al "
                  "{al}) e ore diverse: {ora} e {altra_ora}. Controllare gli orari del file."}});
    c.push_back({Check::ListDateOutsideSchoolYear, "K-CTR-145", A, N, "Date di un orario fuori dall'anno della scuola",
                 {"L'utente {utente} ha un orario dal {dal} al {al}, fuori dagli orari della scuola {scuola} (dal {scuola_dal} al "
                  "{scuola_al}): forse una data scritta male nel file, o un anno scolastico sbagliato (--anno-scolastico)."}});
    c.push_back({Check::ListUnlockNotNeeded, "K-CTR-146", A, N, "Sblocco che forse non serve piu'",
                 {"L'utente {utente} e' attivo: lo sblocco della tratta \"{tratta}\" non serve piu' (si toglie con kzero sblocco "
                  "--togli).",
                  "Lo sblocco della tratta \"{tratta}\" dell'utente {utente} riguarda una tratta che il committente non gli da' piu' "
                  "(percorsi): forse non serve piu' (si toglie con kzero sblocco --togli)."}});
    c.push_back({Check::ListUserOutOfList, "K-CTR-147", A, N, "Utente non piu' nell'elenco del committente",
                 {"L'utente {utente} non e' piu' nell'elenco del committente: resta solo per gli sblocchi ({sblocchi}) e non entra mai "
                  "nel piano. Quando non servono piu', toglierli (kzero sblocco --togli): l'utente se ne andra' alla prossima lettura "
                  "completa.",
                  "L'utente {utente} non e' piu' nell'elenco del committente e non ha piu' sblocchi: se ne andra' alla prossima "
                  "lettura completa."}});
    // K-020: lo stato delle modifiche a mano che resta nell'elenco (anche in kzero controlla).
    c.push_back({Check::ListManualPending, "K-CTR-153", A, N, "Modifica a mano non ancora confermata dal file",
                 {"L'utente {utente} ha il campo \"{campo}\" cambiato a mano il {data} ({riferimento}), non ancora confermato da un "
                  "file del committente: alla prossima lettura, se il file ha ancora il valore di prima resta il valore a mano; se ha "
                  "un valore nuovo vince il file.",
                  "L'utente {utente} e' stato rimesso a mano nell'elenco il {data} ({riferimento}), e nessun file del committente lo ha "
                  "ancora riportato: resta nell'elenco (con i suoi sblocchi) finche' un file lo porta."}});
    c.push_back({Check::ListAddedByHand, "K-CTR-154", A, N, "Utente aggiunto a mano, non ancora nel file",
                 {"L'utente {utente} e' stato aggiunto a mano il {data} ({riferimento}) e non e' ancora in un file del committente: "
                  "resta (anche se una lettura completa non lo ha) finche' il file lo porta, o finche' lo si toglie a mano."}});
    c.push_back({Check::ListRemovedByHand, "K-CTR-155", A, N, "Utente tolto a mano",
                 {"L'utente {utente} e' stato tolto a mano il {data} ({riferimento}): non entra piu' nel piano e se ne andra' alla "
                  "prima lettura completa del file senza di lui (si annulla con kzero rimetti-in-elenco).",
                  "L'utente {utente} e' stato tolto a mano il {data} ({riferimento}): non entra piu' nel piano e se ne andra', con i suoi "
                  "sblocchi ({sblocchi}), alla prima lettura completa del file senza di lui (si annulla con kzero rimetti-in-elenco)."}});
    const std::string riga = "Riga {riga}, colonna \"{colonna}\": ";
    const std::string non_si_legge = ": la riga non si legge (le altre si', e un utente gia' nell'elenco resta com'e').";
    c.push_back({Check::ListRowUnreadable, "K-CTR-148", E, N, "Riga illeggibile del file del committente",
                 {riga + "la cella ha un errore di Excel o e' troppo lunga" + non_si_legge,
                  riga + "la cella e' vuota, e serve" + non_si_legge,
                  riga + "la scuola \"{scuola}\" non e' una scuola del pacchetto (nessuna ha questo codice esterno del profilo)" +
                      non_si_legge + " Aggiungere il codice esterno alla scuola (scuole.json).",
                  riga + "la scuola \"{scuola}\" vale per piu' scuole del pacchetto (stesso codice esterno)" + non_si_legge,
                  riga + "lo stato non e' una delle parole del profilo" + non_si_legge,
                  riga + "i percorsi sono scritti in un modo che il profilo non conosce" + non_si_legge,
                  riga + "i percorsi hanno la stessa tratta due volte" + non_si_legge,
                  riga + "gli orari sono scritti in un modo che il profilo non conosce" + non_si_legge,
                  riga + "gli orari hanno una sigla di tratta che il profilo non conosce" + non_si_legge,
                  riga + "gli orari hanno una sigla di giorno che il profilo non conosce" + non_si_legge,
                  riga + "gli orari hanno una sigla di periodo che il profilo non conosce" + non_si_legge,
                  riga + "gli orari hanno un'ora scritta male o che non esiste" + non_si_legge,
                  riga + "gli orari hanno una data che non esiste" + non_si_legge,
                  riga + "gli orari hanno un periodo che finisce prima di cominciare" + non_si_legge,
                  riga + "la classe non e' un numero da 0 a 20" + non_si_legge,
                  riga + "nome e scuola sono di due utenti gia' nell'elenco, e non si sa quale sia (K-CTR-142)" + non_si_legge}});
    c.push_back({Check::ListRowHomonyms, "K-CTR-149", E, N, "Righe con lo stesso nome nella stessa scuola",
                 {"Righe {righe}: {quante} utenti con lo stesso nome nella stessa scuola ({scuola}): le righe si fermano, il programma non "
                  "indovina quale sia chi. Gli utenti gia' nell'elenco restano come sono.",
                  "Righe {righe}: {quante} righe ritrovano lo stesso utente {utente}, una con il nome o la scuola di oggi e una con quelli "
                  "di prima di una correzione a mano: le righe si fermano (contano come illeggibili), il programma non indovina quale "
                  "sia quella giusta. L'utente resta com'e'."}});
    c.push_back({Check::ListMaybeSameUser, "K-CTR-150", A, PE, "Forse lo stesso utente, scritto diverso",
                 {"Riga {riga}: il nuovo utente {nuovo} e l'utente {uscito}, che il file non ha piu', hanno la stessa casa e la stessa "
                  "scuola ({scuola}): forse e' lo stesso, scritto diverso. Il programma non li unisce: controllare.",
                  "Riga {riga}: il nuovo utente {nuovo} e l'utente {uscito}, che il file non ha piu', hanno lo stesso nome e la stessa "
                  "casa, il primo nella scuola {scuola}, il secondo nella scuola {scuola_prima}: forse e' lo stesso, che ha cambiato "
                  "scuola. Il programma non li unisce: controllare."},
                 {},
                 {{0, "Riga {riga}: il nuovo utente {nuovo} forse e' un utente che il file non ha piu', scritto diverso (stessa casa e "
                      "stessa scuola). Il programma non li unisce: per vedere quale, --includi-dati-personali."},
                  {1, "Riga {riga}: il nuovo utente {nuovo} forse e' un utente che il file non ha piu' e che ha cambiato scuola (stesso "
                      "nome e stessa casa). Il programma non li unisce: per vedere quale, --includi-dati-personali."}}});
    c.push_back({Check::ListExitsNotApplied, "K-CTR-151", A, N, "Elenco completo con righe illeggibili: uscite non applicate",
                 {"L'elenco e' completo ma {righe:# riga non si legge|# righe non si leggono}: le uscite non si applicano (chi non e' nel file resta). "
                  "Correggere le righe nel file, o chiedere al committente, e rileggerlo."}});
    c.push_back({Check::ListStopNotRecognized, "K-CTR-152", A, N, "Fermata indicata non riconosciuta",
                 {riga + "la fermata indicata non e' un luogo del pacchetto (ne' per il codice esterno del profilo ne' per il nome tra "
                         "i luoghi del comune della casa): resta il testo, dato personale. Per riconoscerla, aggiungere il codice "
                         "esterno o il nome alternativo al luogo (luoghi.json)."}});
    // K-020: le modifiche a mano alla lettura del file.
    c.push_back({Check::ListFileNotUpdated, "K-CTR-156", A, N, "Il file ha ancora il valore di prima: resta il valore a mano",
                 {"Riga {riga}: per l'utente {utente} il file ha ancora il valore di prima del campo \"{campo}\", cambiato a mano il "
                  "{data} ({riferimento}): il file non e' ancora aggiornato, resta il valore a mano.",
                  "L'utente {utente}, rimesso a mano nell'elenco il {data} ({riferimento}), non e' nel file completo: il file non e' ancora "
                  "aggiornato (per lui l'utente e' ancora fuori), l'utente resta nell'elenco."}});
    c.push_back({Check::ListFileNewerValue, "K-CTR-157", A, N, "Il file ha un valore nuovo: vince sulla modifica a mano",
                 {"Riga {riga}: per l'utente {utente} il file ha un valore nuovo del campo \"{campo}\", diverso sia da quello cambiato a "
                  "mano il {data} ({riferimento}) sia da quello di prima: il committente l'ha cambiato dopo, vince il file. Se non e' "
                  "cosi', cambiarlo di nuovo a mano.",
                  "Riga {riga}: l'utente {utente} ha la colonna \"{campo}\" cambiata a mano il {data} ({riferimento}), ma il profilo "
                  "non ha piu' quella colonna: vince il file. Se serve, cambiare a mano gli orari della colonna nuova."}});
    c.push_back({Check::ListAddedNowInFile, "K-CTR-158", A, N, "Utente aggiunto a mano, ora nel file: vale il file",
                 {"Riga {riga}: l'utente {utente}, aggiunto a mano il {data} ({riferimento}), ora e' nel file, con il campo \"{campo}\" "
                  "diverso da quello scritto all'aggiunta: vale il file. Se non e' cosi', cambiarlo a mano."}});
    c.push_back({Check::ListRemovedStillInFile, "K-CTR-159", A, N, "Utente tolto a mano che il file ha ancora",
                 {"Riga {riga}: l'utente {utente}, tolto a mano il {data} ({riferimento}), e' ancora nel file: resta fuori (nessun suo "
                  "campo si aggiorna) e se ne andra' alla prima lettura completa senza di lui. Se deve restare, kzero "
                  "rimetti-in-elenco."}});
}

void aggiungi_orari(std::vector<DefinizioneControllo>& c) {
    const Livello E = Livello::Errore, A = Livello::Avviso;
    const Classe N = Classe::Comune, PE = Classe::Personale;
    const std::string motivi = "{motivi}";
    const auto regola = [&](Check errore, const char* codice_errore, Check avviso, const char* codice_avviso, const char* descr_errore,
                            const char* descr_avviso, const std::vector<Pezzo>& pezzi, const std::string& verbo,
                            const std::string& verbo_forse) {
        const std::string t = "La persona {persona} " + verbo + " la regola {regola} ({fonte}): ";
        const std::string tf = "La persona {persona} " + verbo_forse + " la regola {regola} ({fonte}): ";
        const std::string r = "La persona {persona} " + verbo + " una regola sugli orari (dati personali: riservati)";
        const std::string rf = "La persona {persona} " + verbo_forse + " una regola sugli orari (dati personali: riservati)";
        DefinizioneControllo e(errore, codice_errore, E, PE, descr_errore, componi(t, pezzi, ""), {}, componi_personali(r, pezzi, ""));
        DefinizioneControllo a(avviso, codice_avviso, A, PE, descr_avviso, componi(tf, pezzi, motivi), {}, componi_personali(rf, pezzi, motivi));
        for (DefinizioneControllo* d : {&e, &a}) {
            d->piano = true;
            d->personali_se_nascosti = true;
            d->dal_tipo = true;
        }
        c.push_back(e);
        c.push_back(a);
    };

    c.push_back({Check::TimeCategoryMissing, "K-CTR-101", A, N, "Categorie di tempo non dette (aziende.json versione 1)",
                 {"L'azienda {azienda} non dice la categoria di tempo dei tipi di attivita' {tipi} ne' come contano le soste non "
                  "scritte tra due elementi della giornata (aziende.json versione 1): per prudenza quelle attivita' contano come "
                  "altre mansioni e le soste come disponibilita'. Le violazioni che vengono solo da questa prudenza sono avvisi.",
                  "L'azienda {azienda} non dice come contano le soste non scritte tra due elementi della giornata (aziende.json "
                  "versione 1): per prudenza contano come disponibilita'. Le violazioni che vengono solo da questa prudenza sono "
                  "avvisi.",
                  "L'azienda {azienda} non dice la categoria di tempo dei tipi di attivita' {tipi}: per prudenza contano come altre "
                  "mansioni. Le violazioni che vengono solo da questa prudenza sono avvisi."}});
    c.push_back({Check::RegimeUndeterminable, "K-CTR-102", A, N, "Regime non determinabile: corsa senza i km del percorso",
                 {"La corsa {corsa} non ha i km del percorso (sui passaggi o i km totali): non si sa se valgono i regimi {regimi}, che "
                  "dipendono dal percorso. Per prudenza si controlla come se valessero, con avvisi da confermare."}});
    {
        DefinizioneControllo d(Check::ClockChangeCrossed, "K-CTR-103", A, N, "Turno che attraversa il cambio dell'ora",
                               {"Il turno {turno} attraversa il cambio dell'ora {giorni}: le durate del programma sono differenze tra "
                                "gli orari scritti e possono avere un'ora in piu' o in meno. Va controllato a mano."});
        d.piano = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::PartialVerification, "K-CTR-104", A, N, "Regola sugli orari verificata solo in parte",
                               {"La regola {regola} ({fonte}) si verifica solo in parte {giorni} (persone: {persone}): i suoi periodi "
                                "escono dal periodo del pacchetto e i dati di fuori non ci sono. Non vuol dire \"regolare\": va "
                                "controllato con i turni di prima o di dopo."});
        d.piano = true;
        d.dal_tipo = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::ReturnStopBelowCountedStops, "K-CTR-105", A, N,
                               "Fermo minimo del rientro dentro le soste contate come lavoro",
                               {"Il fermo minimo del rientro dell'azienda {di_chi} ({fermo}) non supera le soste che la regola {regola} "
                                "({fonte}) conta per intero come {misura} (fino a {soste}): in un rientro cosi' breve il tempo fermo "
                                "resta lavoro.",
                                "Il fermo minimo del rientro della persona {di_chi} ({fermo}) non supera le soste che la regola {regola} "
                                "({fonte}) conta per intero come {misura} (fino a {soste}): in un rientro cosi' breve il tempo fermo "
                                "resta lavoro."},
                               {{1, PE}},
                               {{1, "Il fermo minimo del rientro della persona {di_chi} non supera le soste che la regola {regola} "
                                    "({fonte}) conta per intero come lavoro (dati personali: riservati)."}});
        d.personali_se_nascosti = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::ChoiceLooserThanLaw, "K-CTR-106", A, N, "Scelta sugli orari piu' larga della legge",
                               {"La scelta dell'azienda {di_chi} ({tipo}: {valore}) e' piu' larga della legge: la regola {regola} "
                                "({fonte}) ha {legge}. Vale la legge, che resta sempre sopra.",
                                "La scelta della persona {di_chi} ({tipo}: {valore}) e' piu' larga della legge: la regola {regola} "
                                "({fonte}) ha {legge}. Vale la legge, che resta sempre sopra."},
                               {{1, PE}},
                               {{1, "Una scelta della persona {di_chi} sugli orari ({tipo}) e' piu' larga della legge (regola {regola}, "
                                    "{fonte}; dati personali: riservati). Vale la legge, che resta sempre sopra."}});
        d.personali_se_nascosti = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::EmployeeWithoutLaw, "K-CTR-107", A, PE, "Dipendente senza nessuna legge sugli orari nei dati",
                               {"La persona {persona} e' dipendente, ma {giorni} nessuna legge sugli orari dei dati vale per lei: il "
                                "programma non giudica gli orari di quei giorni (non vuol dire \"regolare\"). Serve il regime che vale, "
                                "nelle norme dell'azienda."},
                               {},
                               {{0, "La persona {persona} lavora {giorni} senza nessuna legge sugli orari dei dati che valga per lei "
                                    "(dati personali: riservati): il programma non giudica gli orari di quei giorni (non vuol dire "
                                    "\"regolare\")."}});
        d.piano = true;
        d.dal_tipo = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::UntreatedLawCase, "K-CTR-108", A, PE, "Caso di una legge sugli orari che il programma non tratta",
                               {"Nel turno {turno} la corsa {corsa} ha piu' autisti a bordo {giorni}: il regime {regime} ha regole sulla "
                                "multipresenza ({fonte}) che il programma non tratta. Va controllato a mano."},
                               {},
                               {{0, "Nel turno {turno} la corsa {corsa} ha piu' autisti a bordo {giorni}: un caso di una legge sugli "
                                    "orari che il programma non tratta (multipresenza; dati personali: riservati). Va controllato a "
                                    "mano."}});
        d.piano = true;
        d.personali_se_nascosti = true;
        d.dal_tipo = true;
        c.push_back(d);
    }
    {
        DefinizioneControllo d(Check::DaysNearLimit, "K-CTR-109", A, PE, "Giornate di lavoro vicine al limite",
                               {"La persona {persona} si avvicina al limite della regola {regola} ({fonte}): {misurato} giornate di "
                                "lavoro in {anni} anni, massimo {limite} (l'avviso scatta quando ne mancano {margine} o meno), {giorni}."},
                               {},
                               {{0, "La persona {persona} si avvicina al limite delle giornate di lavoro di una regola sugli orari "
                                    "(dati personali: riservati), {giorni}."}});
        d.piano = true;
        d.personali_se_nascosti = true;
        d.dal_tipo = true;
        c.push_back(d);
    }
    regola(Check::LawWorkViolated, "K-CTR-110", Check::LawWorkToConfirm, "K-CTR-111", "Lavoro oltre una regola sugli orari",
           "Lavoro forse oltre una regola sugli orari (da confermare)", kLavoro, "supera", "potrebbe superare");
    {
        std::vector<Pezzo> p = straordinario("{giorni}");
        for (const Pezzo& x : straordinario(kSettimana)) p.push_back(x);
        const std::string t = "Straordinario: la persona {persona} ha ";
        std::vector<std::string> m;
        std::map<int, std::string> pers;
        for (std::size_t i = 0; i < p.size(); ++i) {
            const std::string quando = i < 3 ? "{giorni}" : kSettimana;
            m.push_back(t + p[i].cosa + (i < 3 ? " nella giornata" : "") + ", " + p[i].quando + motivi + ".");
            pers[static_cast<int>(i)] = "Straordinario: la persona {persona} supera il lavoro normale di una regola sugli orari (dati "
                                        "personali: riservati), " + quando + motivi + ".";
        }
        DefinizioneControllo d(Check::LawOvertime, "K-CTR-112", A, PE, "Straordinario", m, {}, pers);
        d.piano = true;
        d.personali_se_nascosti = true;
        d.dal_tipo = true;
        c.push_back(d);
    }
    regola(Check::LawDrivingViolated, "K-CTR-113", Check::LawDrivingToConfirm, "K-CTR-114", "Guida oltre una regola sugli orari",
           "Guida forse oltre una regola sugli orari (da confermare)", kGuida, "supera", "potrebbe superare");
    regola(Check::LawDailyRestViolated, "K-CTR-115", Check::LawDailyRestToConfirm, "K-CTR-116",
           "Riposo giornaliero sotto una regola sugli orari", "Riposo giornaliero forse sotto una regola sugli orari (da confermare)",
           kRiposoGiornaliero, "non rispetta", "potrebbe non rispettare");
    regola(Check::LawWeeklyRestViolated, "K-CTR-117", Check::LawWeeklyRestToConfirm, "K-CTR-118",
           "Riposo settimanale sotto una regola sugli orari", "Riposo settimanale forse sotto una regola sugli orari (da confermare)",
           kRiposoSettimanale, "non rispetta", "potrebbe non rispettare");
    {
        const std::string t = "La persona {persona} supera le ore massime del suo contratto: ";
        const std::string tf = "La persona {persona} potrebbe superare le ore massime del suo contratto: ";
        const std::string r = "La persona {persona} supera le ore massime del suo contratto (dati personali: riservati)";
        const std::string rf = "La persona {persona} potrebbe superare le ore massime del suo contratto (dati personali: riservati)";
        DefinizioneControllo e(Check::ContractHoursExceeded, "K-CTR-119", E, PE, "Ore massime del contratto della persona superate",
                               componi(t, kContratto, ""), {}, componi_personali(r, kContratto, ""));
        DefinizioneControllo a(Check::ContractHoursToConfirm, "K-CTR-120", A, PE,
                               "Ore massime del contratto della persona forse superate (da confermare)", componi(tf, kContratto, motivi),
                               {}, componi_personali(rf, kContratto, motivi));
        e.piano = a.piano = true;
        e.dal_tipo = a.dal_tipo = true;   // K-013: il lavoro contato dai regimi che dipendono dal tipo di servizio
        c.push_back(e);
        c.push_back(a);
    }
    {
        std::vector<std::string> me, ma;
        std::map<int, std::string> pe, pa;
        for (int chi_sceglie = 0; chi_sceglie < 2; ++chi_sceglie)
            for (std::size_t i = 0; i < kScelte.size(); ++i) {
                const std::string di = chi_sceglie == 0 ? "dell'azienda" : "della persona";
                const Pezzo& x = kScelte[i];
                me.push_back("La persona {persona} supera un limite rigido " + di + " sugli orari: " + x.cosa + ", " + x.quando + ".");
                ma.push_back("La persona {persona} non rispetta una scelta " + di + " sugli orari: " + x.cosa + ", " + x.quando + motivi + ".");
                if (chi_sceglie == 1) {
                    const int v = static_cast<int>(kScelte.size() + i);
                    pe[v] = "La persona {persona} supera un limite rigido che ha scelto sugli orari (dati personali: riservati), " + x.quando + ".";
                    pa[v] = "La persona {persona} non rispetta una sua scelta sugli orari (dati personali: riservati), " + x.quando + motivi + ".";
                }
            }
        DefinizioneControllo e(Check::ChoiceLimitViolated, "K-CTR-121", E, PE, "Limite rigido dell'azienda o della persona superato",
                               me, {}, pe);
        DefinizioneControllo a(Check::ChoiceNotRespected, "K-CTR-122", A, PE, "Scelta dell'azienda o della persona non rispettata",
                               ma, {}, pa);
        e.piano = a.piano = true;
        e.dal_tipo = a.dal_tipo = true;   // K-013: le scelte sul lavoro, con il lavoro contato dai regimi che dipendono dal tipo
        c.push_back(e);
        c.push_back(a);
    }
    {
        const std::string dove = "La persona {persona} rientra a {luogo} tra la corsa {corsa} e la corsa {corsa_dopo} e resta li' {fermo}";
        const std::vector<std::string> perche = {
            ", meno del fermo minimo di {fermo_minimo}: il rientro non e' giustificato",
            "; il luogo dopo e' lo stesso, quindi tutta la guida a vuoto dei trasferimenti ({guida}) e' in piu' e con il fattore "
            "{fattore} servono almeno {servono} di fermo: il rientro non e' giustificato",
            "; i km a vuoto dei trasferimenti sono {km}, oltre il massimo di {km_massimi}: il rientro non e' giustificato"};
        const std::string riservato_r = "La persona {persona} rientra a {luogo} tra la corsa {corsa} e la corsa {corsa_dopo}: il rientro "
                                        "non e' giustificato secondo la sua chiave del rientro (dati personali: riservati)";
        std::vector<std::string> me, ma;
        std::map<int, std::string> pe, pa;
        for (std::size_t i = 0; i < perche.size(); ++i) {
            me.push_back(dove + perche[i] + " (limite rigido), {giorni}.");
            ma.push_back(dove + perche[i] + ", {giorni}.");
            pe[static_cast<int>(i)] = riservato_r + " (limite rigido), {giorni}.";
            pa[static_cast<int>(i)] = riservato_r + ", {giorni}.";
        }
        DefinizioneControllo e(Check::ReturnNotJustifiedLimit, "K-CTR-123", E, PE, "Rientro non giustificato (limite rigido)", me, {}, pe);
        DefinizioneControllo a(Check::ReturnNotJustified, "K-CTR-124", A, PE, "Rientro non giustificato", ma, {}, pa);
        DefinizioneControllo g(
            Check::ReturnNotJudged, "K-CTR-125", A, PE, "Rientro non giudicato: servono le distanze o i km",
            {dove + " (guida a vuoto dei trasferimenti {guida}): senza le distanze non si sa quanta guida e' in piu' rispetto alla "
                    "corsa diretta, e il rientro non si giudica (contando tutta la guida come in piu' servirebbero {servono} di fermo), "
                    "{giorni}.",
             dove + ": i trasferimenti non hanno tutti i km a vuoto e la chiave del rientro ha un massimo di {km_massimi}, quindi il "
                    "rientro non si giudica, {giorni}."},
            {},
            {{0, "La persona {persona} rientra a {luogo} tra la corsa {corsa} e la corsa {corsa_dopo}: senza le distanze il rientro "
                 "non si giudica (dati personali: riservati), {giorni}."},
             {1, "La persona {persona} rientra a {luogo} tra la corsa {corsa} e la corsa {corsa_dopo}: senza i km a vuoto dei "
                 "trasferimenti il rientro non si giudica (dati personali: riservati), {giorni}."}});
        for (DefinizioneControllo* d : {&e, &a, &g}) {
            d->piano = true;
            d->personali_se_nascosti = true;
            c.push_back(*d);
        }
    }
    // --- Modo delle corse: OUT o tachigrafo (K-011 aggiunta 1) ---
    {
        // Le regole del regime seguito per scelta dell'azienda (tachigrafo): le varianti sono quelle delle regole di legge,
        // per famiglia: lavoro 0-12, guida 13-19, riposo giornaliero 20-24, riposo settimanale 25-29.
        std::vector<Pezzo> pezzi;
        for (const std::vector<Pezzo>* v : {&kLavoro, &kGuida, &kRiposoGiornaliero, &kRiposoSettimanale}) pezzi.insert(pezzi.end(), v->begin(), v->end());
        const std::string scelta = ", che l'azienda segue per scelta con il tachigrafo";
        // Se il regime per scelta dipende dal tipo di servizio (quello di legge ne dipende, oppure la scelta viene anche dal tipo
        // di servizio: K-011 aggiunta 2, decisione dell'arbitro) il problema rivela un dato particolare: dal_tipo (K-013; prima
        // varianti doppie, +30).
        DefinizioneControllo e(Check::ChosenRegimeLimit, "K-CTR-127", E, PE, "Regola seguita per scelta (tachigrafo) superata: limite rigido",
                               componi("La persona {persona} non rispetta la regola {regola} ({fonte})" + scelta + " (limite rigido): ", pezzi, ""),
                               {},
                               componi_personali("La persona {persona} non rispetta una regola sugli orari" + scelta +
                                                     " (limite rigido; dati personali: riservati)",
                                                 pezzi, ""));
        DefinizioneControllo a(Check::ChosenRegimeNotRespected, "K-CTR-128", A, PE, "Regola seguita per scelta (tachigrafo) non rispettata",
                               componi("La persona {persona} non rispetta la regola {regola} ({fonte})" + scelta + ": ", pezzi, motivi),
                               {},
                               componi_personali("La persona {persona} non rispetta una regola sugli orari" + scelta +
                                                     " (dati personali: riservati)",
                                                 pezzi, motivi));
        for (DefinizioneControllo* d : {&e, &a}) {
            d->piano = true;
            d->personali_se_nascosti = true;
            d->dal_tipo = true;
            c.push_back(*d);
        }
    }
    {
        // K-011 aggiunta 2: testi veri in ogni caso, anche dove la legge non vuole il regime (allora c'e' anche K-CTR-134).
        const std::string dopo = " Se con i dati scritti vale il regime, il programma pianifica comunque OUT, come ha scelto l'azienda, ma "
                                 "non vuol dire \"regolare\": nella lettura prudente vale la legge come la calcolano i dati, e le violazioni che "
                                 "ne nascono sono avvisi con il motivo della forzatura.";
        // La forzatura e' un dato comune, sempre visibile (decisione del supervisore): anche a chi ha solo i dati particolari
        // (K-011 aggiunta 2). Motivo e chi sono valori personali: senza i dati personali diventano "riservato".
        const std::string chi = " Motivo: {motivo}; scritta da {chi} il {quando}";
        std::vector<std::string> m;
        for (int fino = 0; fino < 2; ++fino)
            for (const char* dove : {"la corsa {corsa}", "il servizio {servizio}"}) {
                const std::string testa = std::string("Forzatura dell'azienda {azienda}: ") + dove +
                                          " si fa OUT per scelta cosciente dell'azienda, qualunque cosa dicano i dati scritti sul regime {regime}.";
                const std::string fine = fino ? ". Vale fino al {fino_al}." : ".";
                m.push_back(testa + chi + fine + dopo);
            }
        DefinizioneControllo d(Check::ModeForced, "K-CTR-129", A, N, "Forzatura dell'azienda: OUT per scelta cosciente", m);
        c.push_back(d);
    }
    {
        // Varianti: sulla corsa (0, 2) o sul servizio (1, 3); con piu' violazioni (0, 1) o una sola (2, 3).
        std::vector<std::string> m;
        for (const char* quante : {"ci sarebbero {violazioni} violazioni", "ci sarebbe una violazione"})
            for (const char* dove : {"sulla corsa {corsa}", "sul servizio {servizio}"})
                m.push_back(std::string("Rischio della forzatura dell'azienda {azienda} ") + dove +
                            ": se la forzatura e' sbagliata, con il regime {regime} " + quante + " ({regole}; persone: {persone}), {giorni}.");
        // Quali regole varrebbero e per quante persone dipende anche dal loro rapporto (es. il D.Lgs. 234): dato personale.
        std::map<int, std::string> r;
        for (int v = 0; v < 4; ++v)
            r[v] = std::string("Rischio della forzatura dell'azienda {azienda} ") + (v % 2 == 0 ? "sulla corsa {corsa}" : "sul servizio {servizio}") +
                   ": se la forzatura e' sbagliata, con il regime {regime} ci sarebbero violazioni della legge (quali e per chi: dati "
                   "personali, riservati), {giorni}.";
        DefinizioneControllo d(Check::ModeForcedRisk, "K-CTR-130", A, PE, "Rischio di una forzatura dell'azienda", m, {}, r);
        d.piano = true;
        d.dal_tipo = true;   // K-013: quando il regime dipende dal tipo di servizio
        c.push_back(d);
    }
    {
        // K-011 aggiunta 2: testi veri in ogni caso, anche dove l'esclusione non e' da confermare (allora c'e' anche K-CTR-135).
        const std::string dopo = " Se l'esclusione e' da confermare, il programma la tratta come certa, senza ripetere gli avvisi da confermare su "
                                 "ogni corsa.";
        // K-011 aggiunta 2: la dichiarazione e' un dato particolare (c'e' solo dove l'esclusione e' da confermare, quindi dice
        // il tipo di servizio): di base si conta soltanto; motivo e chi solo con tutti e due i permessi.
        DefinizioneControllo d(Check::ModeDeclared, "K-CTR-131", A, Classe::Particolare, "Dichiarazione dell'azienda: escluso dal regime",
                               {"Dichiarazione dell'azienda {azienda}: la corsa {corsa} e' dichiarata esclusa dal regime {regime}. Motivo: "
                                "\"{motivo}\"; scritta da {chi} il {quando}." + dopo,
                                "Dichiarazione dell'azienda {azienda}: il servizio {servizio} e' dichiarato escluso dal regime {regime}. Motivo: "
                                "\"{motivo}\"; scritta da {chi} il {quando}." + dopo},
                               {},
                               {{0, "Dichiarazione dell'azienda {azienda}: la corsa {corsa} e' dichiarata esclusa dal regime {regime}. Il motivo "
                                    "e chi l'ha scritta sono dati personali (riservati); scritta il {quando}." + dopo},
                                {1, "Dichiarazione dell'azienda {azienda}: il servizio {servizio} e' dichiarato escluso dal regime {regime}. Il "
                                    "motivo e chi l'ha scritta sono dati personali (riservati); scritta il {quando}." + dopo}});
        d.personali_se_nascosti = true;
        c.push_back(d);
    }
    {
        const std::string vince = " non vale: con i dati scritti vale il regime {regime} (il mezzo, i km del percorso o il tipo di servizio), "
                                  "quindi vale la legge, {giorni}. Per pianificare comunque OUT serve una forzatura cosciente sulla corsa o "
                                  "sul servizio.";
        DefinizioneControllo d(Check::ModeOutNotValid, "K-CTR-132", A, N, "OUT dove la legge vuole il regime: vale la legge",
                               {"La scelta OUT dell'azienda {azienda} per il tipo di servizio della corsa {corsa}" + vince,
                                "La scelta OUT dell'azienda {azienda} per il servizio {servizio} sulla corsa {corsa}" + vince,
                                "La scelta OUT dell'azienda {azienda} per la corsa {corsa}" + vince,
                                "Il modo OUT della corsa {corsa} (servizi con scelte diverse, impostazione dell'azienda {azienda})" + vince,
                                "Il modo OUT della corsa {corsa} (tipi di servizio con scelte diverse, impostazione dell'azienda {azienda})" + vince},
                               {{0, Classe::Particolare}, {4, Classe::Particolare}});   // 4: K-011 aggiunta 2
        d.piano = true;
        d.dal_tipo = true;   // K-013: quando il regime dipende dal tipo di servizio
        c.push_back(d);
    }
    {
        const std::string dopo = ", {giorni}. Conviene scrivere la scelta per la corsa.";
        DefinizioneControllo d(
            Check::ModeMixed, "K-CTR-133", A, N, "Corsa con servizi con scelte diverse (OUT e tachigrafo)",
            {"La corsa {corsa} ha servizi di tipi diversi con scelte diverse dell'azienda {azienda} (OUT e tachigrafo): decide "
             "l'impostazione dell'azienda per le scelte diverse, quindi tachigrafo (regime {regime})" + dopo,
             "La corsa {corsa} ha servizi di tipi diversi con scelte diverse dell'azienda {azienda} (OUT e tachigrafo): decide "
             "l'impostazione dell'azienda per le scelte diverse, quindi OUT (regime {regime})" + dopo,
             "La corsa {corsa} ha servizi con scelte diverse dell'azienda {azienda} (OUT e tachigrafo): decide l'impostazione "
             "dell'azienda per le scelte diverse, quindi tachigrafo (regime {regime})" + dopo,
             "La corsa {corsa} ha servizi con scelte diverse dell'azienda {azienda} (OUT e tachigrafo): decide l'impostazione "
             "dell'azienda per le scelte diverse, quindi OUT (regime {regime})" + dopo},
            {{0, Classe::Particolare}, {1, Classe::Particolare}});
        d.piano = true;
        c.push_back(d);
    }
    {
        // K-011 aggiunta 2: il programma dice all'azienda quando una forzatura o una dichiarazione non cambia niente.
        // Varianti: sulla corsa (0, 2) o sul servizio (1, 3); vale in qualche giorno senza cambiare niente (0, 1) oppure nessun
        // giorno con una persona (2, 3).
        const std::string nessun = ": non c'e' nessun giorno del periodo in cui valga per una corsa fatta da una persona (la corsa non c'e', "
                                   "non la fa nessuno, oppure la forzatura e' gia' finita).";
        DefinizioneControllo f(Check::ModeForcedUseless, "K-CTR-134", A, N, "Forzatura che non serve",
                               {"La forzatura dell'azienda {azienda} sulla corsa {corsa} non cambia niente nel periodo del pacchetto: dove vale, con "
                                "i dati scritti il regime {regime} non vale con certezza (se e' da confermare, serve la dichiarazione, non la "
                                "forzatura).",
                                "La forzatura dell'azienda {azienda} sul servizio {servizio} non cambia niente nel periodo del pacchetto: dove vale, "
                                "con i dati scritti il regime {regime} non vale con certezza (se e' da confermare, serve la dichiarazione, non la "
                                "forzatura).",
                                "La forzatura dell'azienda {azienda} sulla corsa {corsa} (regime {regime}) non cambia niente nel periodo del "
                                "pacchetto" + nessun,
                                "La forzatura dell'azienda {azienda} sul servizio {servizio} (regime {regime}) non cambia niente nel periodo del "
                                "pacchetto" + nessun});
        f.piano = true;
        f.dal_tipo = true;   // K-013: quando il regime dipende dal tipo di servizio
        c.push_back(f);
        // La dichiarazione e' un dato particolare: anche il suo avviso.
        DefinizioneControllo d(Check::ModeDeclaredUseless, "K-CTR-135", A, Classe::Particolare, "Dichiarazione che non serve",
                               {"La dichiarazione dell'azienda {azienda} sulla corsa {corsa} non cambia niente nel periodo del pacchetto: dove "
                                "vale, l'esclusione dal regime {regime} non e' da confermare.",
                                "La dichiarazione dell'azienda {azienda} sul servizio {servizio} non cambia niente nel periodo del pacchetto: "
                                "dove vale, l'esclusione dal regime {regime} non e' da confermare.",
                                "La dichiarazione dell'azienda {azienda} sulla corsa {corsa} (regime {regime}) non cambia niente nel periodo del "
                                "pacchetto: non c'e' nessun giorno del periodo in cui valga per una corsa fatta da una persona.",
                                "La dichiarazione dell'azienda {azienda} sul servizio {servizio} (regime {regime}) non cambia niente nel periodo "
                                "del pacchetto: non c'e' nessun giorno del periodo in cui valga per una corsa fatta da una persona."});
        d.piano = true;
        c.push_back(d);
    }
    c.push_back({Check::WorkRuleIncoherent, "K-CTR-126", E, N, "Regola sugli orari scritta in modo incoerente",
                 {"Il regime {regime} ha piu' di un conteggio del lavoro (tipo conteggio_lavoro): ne serve uno solo.",
                  "Il regime {regime} ha regole sul lavoro ma nessun conteggio del lavoro (tipo conteggio_lavoro): non si sa cosa conta "
                  "come lavoro.",
                  "Il regime {regime} prende le condizioni sulla corsa da un regime che a sua volta le prende da un altro, o da se "
                  "stesso (come_regime): va indicato il regime che ha le condizioni.",
                  "Nel regime {regime} la regola {regola} (guida massima tra due riposi) non trova un riposo giornaliero misurato "
                  "\"24_ore_dalla_fine_del_riposo\" nello stesso regime: non si sa dove finisce il periodo.",
                  "Nel regime {regime} la regola {regola} ({tipo}) ha il normale uguale o oltre il massimo.",
                  "Nel regime {regime} la regola {regola} ({tipo}) ha l'estensione che non supera il massimo.",
                  "Nel regime {regime} la regola {regola} ({tipo}) ha il riposo ridotto piu' lungo del minimo.",
                  "Nel regime {regime} la regola {regola} ({tipo}) ha il normale ma non dice cosa chiede la legge per lo "
                  "straordinario (campo straordinario).",
                  "Nel regime {regime} la regola {regola} ({tipo}) limita i riposi giornalieri ridotti tra due riposi settimanali, ma "
                  "il regime non ha un riposo settimanale.",
                  "Nel regime {regime} la regola {regola} ({tipo}) ha la fascia notturna che comincia e finisce alla stessa ora."}});
}

}  // namespace

const std::vector<DefinizioneControllo>& catalogo_controlli() {
    // Nuovi controlli: codice successivo all'ultimo. Un codice non si cambia e non si riusa mai.
    static const std::vector<DefinizioneControllo> catalogo = [] {
        const Livello E = Livello::Errore, A = Livello::Avviso;
        // Cosa rivela il problema in se' (codice, messaggio, che ci sia): nessun dato personale o particolare (N), un dato
        // personale (PE) o un dato particolare, sulla salute (PA). Vedi docs/controlli.md.
        const Classe N = Classe::Comune, PE = Classe::Personale, PA = Classe::Particolare;
        std::vector<DefinizioneControllo> c = {
            // Forma dei file
            {Check::MissingManifest, "K-CTR-001", E, N, "Manca il manifesto",
             {"Manca il file pacchetto.json, il manifesto del pacchetto: senza manifesto il pacchetto non si puo' controllare."}},
            {Check::UnreadableFile, "K-CTR-002", E, N, "File illeggibile",
             {"Il file non si riesce a leggere (permessi o disco): non e' stato letto.",
              "Il file e' un collegamento che non porta a nessun file (il file a cui portava e' stato spostato o cancellato): "
              "non e' stato letto."}},
            {Check::InvalidJson, "K-CTR-003", E, N, "JSON non valido",
             {"Il file non e' un JSON valido: errore di scrittura alla riga {riga}, colonna {colonna}, o poco prima "
              "(es. una virgola o una parentesi mancante). Il file non e' stato letto.",
              "Il file non e' un JSON valido: alla riga {riga}, colonna {colonna} c'e' un byte zero, che un file JSON non puo' "
              "contenere (di solito il file e' rovinato, es. dopo uno spegnimento improvviso). Il file non e' stato letto.",
              "Il file non e' un JSON valido: alla riga {riga}, colonna {colonna} c'e' un numero troppo grande per essere letto "
              "(es. 1e400). Il file non e' stato letto."}},
            {Check::DuplicateKey, "K-CTR-004", E, N, "Campo ripetuto",
             {"Lo stesso campo compare due volte nello stesso oggetto: va scritto una volta sola. Il file non e' stato letto."}},
            {Check::WrongSchema, "K-CTR-005", E, N, "Schema del file sbagliato o mancante",
             {"Manca il campo \"schema\": per questo file deve essere \"{atteso}\". Il file non e' stato letto.",
              "Il file dichiara lo schema \"{trovato}\", ma questo file deve avere lo schema \"{atteso}\". Il file non e' stato letto."}},
            {Check::UnsupportedVersion, "K-CTR-006", E, N, "Versione dello schema non supportata",
             {"Versione dello schema {versione} non supportata (versioni lette da questo programma: {supportate}). "
              "Il file non e' stato letto.",
              "Manca il numero intero \"schema_versione\" (versioni lette da questo programma: {supportate}). "
              "Il file non e' stato letto."}},
            {Check::SchemaViolation, "K-CTR-007", E, N, "File non conforme allo schema",
             {"Non rispetta lo schema: {dettaglio}. Il file non e' stato usato.",
              // K-014: manca un campo obbligatorio particolare (es. la descrizione del tipo di un servizio "altro").
              "Non rispetta lo schema: {dettaglio}. Il file non e' stato usato."},
             {{1, PA}}},
            {Check::UnknownFile, "K-CTR-008", A, N, "File non riconosciuto",
             {"Il file {file} non fa parte del formato e non e' stato letto (nome scritto male?).",
              "La cartella {file} non fa parte del formato e non e' stata letta."}},
            // Contenuto: errori
            {Check::DuplicateCode, "K-CTR-009", E, N, "Codice doppio",
             {"Il codice {codice} compare due volte tra {elementi}: la prima volta in {prima}."}},
            {Check::UnknownReference, "K-CTR-010", E, N, "Riferimento a un codice inesistente",
             {"Il codice {codice} non esiste tra {elementi}.", "Il codice {codice} non esiste tra {elementi} delle norme {norme}.",
              "Il codice {codice} non esiste tra {elementi} dell'azienda {azienda}."}},
            {Check::WrongPlaceType, "K-CTR-011", E, N, "Luogo del tipo sbagliato",
             {"Il luogo {luogo} non e' una scuola ne' un centro.", "Il luogo {luogo} non e' una rimessa ne' un ricovero esterno."}},
            {Check::InvertedPeriod, "K-CTR-012", E, N, "Fine prima dell'inizio",
             {"Il periodo finisce ({al}) prima di cominciare ({dal}).", "L'orario finisce ({alle}) prima di cominciare ({dalle})."}},
            {Check::DateOutsideCalendar, "K-CTR-013", E, N, "Data fuori dal periodo del calendario",
             {"La data aggiunta {data} e' fuori dal periodo del calendario {calendario} ({dal} - {al}).",
              "La data tolta {data} e' fuori dal periodo del calendario {calendario} ({dal} - {al}).",
              "La sospensione dal {inizio} al {fine} esce dal periodo del calendario {calendario} ({dal} - {al})."}},
            {Check::ContradictoryDate, "K-CTR-014", E, N, "Data contraddittoria nel calendario",
             {"Nel calendario {calendario} la data {data} e' sia aggiunta sia tolta.",
              "Nel calendario {calendario} la data aggiunta {data} cade in una sospensione."}},
            {Check::CalendarWithoutDays, "K-CTR-015", E, N, "Calendario senza nessun giorno",
             {"Il calendario {calendario} non vale in nessun giorno del periodo del pacchetto ({dal} - {al})."}},
            {Check::CalendarCycle, "K-CTR-016", E, N, "Calendario basato su se stesso",
             {"Il calendario {calendario} si basa su se stesso, direttamente o attraverso altri calendari."}},
            {Check::TimeGoesBack, "K-CTR-017", E, N, "Orario che torna indietro in una corsa",
             {"Nella corsa {corsa} l'orario {orario} non sta tra quello del passaggio precedente ({precedente}) "
              "e quello del successivo ({successivo}): l'orario torna indietro.",
              "Nella corsa {corsa} l'orario {orario} viene prima di quello del passaggio precedente ({precedente}): "
              "l'orario torna indietro.",
              "Nella corsa {corsa} la partenza ({partenza}) viene prima dell'arrivo ({arrivo}) nello stesso passaggio."}},
            {Check::AmbiguousStop, "K-CTR-018", E, N, "Nome o codice esterno di fermata che vale per due fermate",
             {"Il nome \"{nome}\" (scritto in forma normalizzata) appartiene a due fermate: {luogo} e {altro}.",
              "Il codice esterno \"{nome}\" (sistema/tipo/codice, in forma normalizzata) appartiene a due fermate: "
              "{luogo} e {altro}."}},
            {Check::NumbersOnlyPersonalData, "K-CTR-019", E, N, "Dati personali in un pacchetto \"solo numeri\"",
             {"Il pacchetto e' di livello \"solo numeri\": il luogo privato {luogo} (casa di una persona) non e' ammesso.",
              "Il pacchetto e' di livello \"solo numeri\": il gruppo {gruppo} elenca i passeggeri uno per uno "
              "({passeggeri}), cosa ammessa solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": la persona {persona} ha il nome, ammesso solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": la persona {persona} ha la casa, ammessa solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": la persona {persona} ha una nota scritta a mano, ammessa solo nel "
              "livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": la rotazione {rotazione} ha una nota scritta a mano (puo' parlare delle "
              "persone), ammessa solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": il servizio fisso {servizio_fisso} ha una nota scritta a mano (puo' "
              "parlare delle persone), ammessa solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": l'assegnazione del {data} del turno {turno} ha una nota scritta a mano "
              "(puo' dire il motivo di un cambio), ammessa solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": il committente privato {committente} ha il nome, ammesso solo nel livello "
              "\"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": il committente privato {committente} ha una nota scritta a mano, ammessa "
              "solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": c'e' l'elenco utenti del committente {committente} ({utenti} utenti uno "
              "per uno, con nome e casa), ammesso solo nel livello \"completo\".",
              "Il pacchetto e' di livello \"solo numeri\": ci sono le schede persona ({persone} persone una per una), ammesse solo nel "
              "livello \"completo\"."},
             {{2, PE}, {3, PE}, {4, PE}, {8, PE}, {9, PE}}},
            {Check::NegativeOnBoard, "K-CTR-020", E, N, "Persone a bordo sotto zero",
             {"Nella corsa {corsa} le persone del gruppo {gruppo} che scendono ({scendono}) sono piu' di quelle a bordo "
              "({a_bordo})."}},
            {Check::WaitOutsideRegulation, "K-CTR-021", E, N, "Attesa concordata fuori dai limiti del regolamento",
             {"L'attesa concordata con {scuola} prima delle lezioni supera il massimo del regolamento {regolamento}, "
              "che vale per il contratto {contratto} (minuti concordati: {minuti}; massimo: {massimo}).",
              "L'attesa concordata con {scuola} dopo le lezioni supera il massimo del regolamento {regolamento}, "
              "che vale per il contratto {contratto} (minuti concordati: {minuti}; massimo: {massimo}).",
              "L'attesa concordata con il centro {scuola} all'andata (dentro l'orario: arrivo fino a {minuti} minuti dopo l'apertura) e' piu' "
              "larga della finestra del regolamento {regolamento}, che vale per il contratto {contratto} ({massimo} minuti): l'accordo puo' "
              "solo stringere la regola.",
              "L'attesa concordata con il centro {scuola} al ritorno (dentro l'orario: partenza da {minuti} minuti prima della chiusura) e' "
              "piu' larga della finestra del regolamento {regolamento}, che vale per il contratto {contratto} ({massimo} minuti): l'accordo "
              "puo' solo stringere la regola."}},
            {Check::MaxSeatsBelowMin, "K-CTR-022", E, N, "Mezzo massimo piu' piccolo del mezzo minimo",
             {"Il mezzo massimo ammesso e' piu' piccolo del mezzo minimo (posti del massimo: {massimo}; del minimo: {minimo}).",
              "Con le regole del contratto {contratto} il mezzo massimo ammesso e' piu' piccolo del mezzo minimo "
              "(posti del massimo: {massimo}; del minimo: {minimo})."}},
            {Check::TransferNotAuthorized, "K-CTR-023", E, N, "Trasbordo in un luogo non autorizzato",
             {"Il trasbordo {trasbordo} avviene in {luogo}, che non e' un punto di trasbordo autorizzato."}},
            {Check::TransferHalfMissing, "K-CTR-024", E, N, "Trasbordo senza la sua meta'",
             {"Il trasbordo {trasbordo} ha la consegna (corsa {corsa}), ma nessuna corsa lo riceve.",
              "Il trasbordo {trasbordo} ha la ricezione (corsa {corsa}), ma nessuna corsa lo consegna."}},
            {Check::TransferLateReceiver, "K-CTR-025", E, N, "Corsa che riceve un trasbordo arrivando dopo la corsa che consegna",
             {"Trasbordo {trasbordo}: la corsa {corsa} arriva a {luogo} alle {arrivo}, ma deve esserci entro le {limite}, "
              "perche' la corsa {corsa_consegna} consegna alle {consegna} (margine del pacchetto in minuti: {margine})."}},
            {Check::TransferHalvesDiffer, "K-CTR-026", E, N, "Meta' del trasbordo che non corrispondono",
             {"Il trasbordo {trasbordo} ha piu' di una consegna.", "Il trasbordo {trasbordo} ha piu' di una ricezione.",
              "Il trasbordo {trasbordo} consegna e riceve sulla stessa corsa {corsa}.",
              "Le due meta' del trasbordo {trasbordo} sono in luoghi diversi: {luogo} e {altro}.",
              "Le due meta' del trasbordo {trasbordo} non hanno lo stesso gruppo, lo stesso numero di persone "
              "o lo stesso passeggero."}},
            {Check::TransferReceiverLeaves, "K-CTR-027", E, N, "Corsa che riceve un trasbordo e riparte prima della consegna",
             {"Trasbordo {trasbordo}: la corsa {corsa} riparte alle {partenza}, prima che la corsa {corsa_consegna} "
              "arrivi alle {consegna}."}},
            {Check::ConnectionWaitArrival, "K-CTR-028", E, N, "Coincidenza da aspettare: partenza prima dell'arrivo",
             {"La corsa {corsa} parte da {luogo} alle {partenza}, prima dell'arrivo di {servizio} alle {arrivo}, "
              "che deve aspettare."}},
            {Check::ConnectionGuaranteeDeparture, "K-CTR-029", E, N, "Coincidenza da garantire: arrivo dopo la partenza",
             {"La corsa {corsa} arriva a {luogo} alle {arrivo}, dopo la partenza di {servizio} alle {partenza}, "
              "che deve garantire."}},
            {Check::ConnectionNotOnTrip, "K-CTR-030", E, N, "Coincidenza in un luogo dove la corsa non passa",
             {"La coincidenza con {servizio} e' a {luogo}, dove la corsa {corsa} non passa."}},
            {Check::CountsDifferFromPassengers, "K-CTR-031", E, N, "Conteggi del gruppo diversi dai passeggeri",
             {"Gruppo {gruppo}, fermata {luogo}: le persone che salgono ({conteggio}) non corrispondono ai passeggeri "
              "che salgono qui ({passeggeri}).",
              "Gruppo {gruppo}, fermata {luogo}: le persone che scendono ({conteggio}) non corrispondono ai passeggeri "
              "che scendono qui ({passeggeri}).",
              "Gruppo {gruppo}, fermata {luogo}: le persone sedute sulla carrozzina non corrispondono ai passeggeri che "
              "salgono qui seduti sulla carrozzina.",
              "Il passeggero {passeggero} sale o scende a {luogo}, che non e' tra le fermate del gruppo {gruppo}.",
              "Gruppo {gruppo}, fermata {luogo}: gli ausili piegati da caricare (carrozzine piegate comprese) non "
              "corrispondono a quelli dei passeggeri che salgono qui."},
             {{2, PA}, {4, PA}}},
            {Check::LotServiceOtherContract, "K-CTR-032", E, N, "Servizio di un altro contratto in un gruppo di servizi",
             {"Il servizio {servizio} ha il contratto {contratto}, ma il gruppo di servizi {gruppo_servizi} e' del "
              "contratto {contratto_gruppo}."}},
            {Check::ServiceInTwoLots, "K-CTR-033", E, N, "Servizio in due gruppi di servizi",
             {"Il servizio {servizio} e' sia nel gruppo di servizi {altro} sia in {gruppo_servizi}."}},
            {Check::GroupNotOnTripServices, "K-CTR-034", E, N, "Corsa che trasporta un gruppo di un servizio che non soddisfa",
             {"La corsa {corsa} trasporta il gruppo {gruppo} del servizio {servizio}, ma non soddisfa quel servizio."}},
            {Check::AssistantNotRequested, "K-CTR-047", E, PA, "Passeggero con un'esigenza che il suo gruppo non riporta",
             {"Il passeggero {passeggero} ha bisogno dell'assistente a bordo, ma il gruppo {gruppo} non richiede "
              "l'assistente."}},
            {Check::NotUtf8, "K-CTR-048", E, N, "File non salvato in UTF-8",
             {"Il file non e' salvato in UTF-8: alla riga {riga}, colonna {colonna} c'e' un carattere scritto in un'altra "
              "codifica (succede con i file salvati come \"ANSI\" da programmi vecchi). Salvarlo di nuovo scegliendo la "
              "codifica UTF-8. Il file non e' stato letto.",
              "Il file e' salvato in UTF-16 (il \"Unicode\" del Blocco note), ma il formato accetta solo UTF-8. Salvarlo di "
              "nuovo scegliendo la codifica UTF-8. Il file non e' stato letto."}},
            {Check::CalendarCombinationCycle, "K-CTR-049", E, N, "Calendario combinato con se stesso",
             {"Il calendario {calendario} aggiunge o toglie i giorni di se stesso, direttamente o attraverso altri "
              "calendari: non si puo' sapere in quali giorni vale."}},
            {Check::ExpiresInPeriod, "K-CTR-050", A, N, "Scadenza dentro il periodo del pacchetto",
             {"L'autorizzazione del mezzo {mezzo} all'uso {uso} (distrazione) scade il {data}, dentro il periodo del pacchetto: "
              "dopo quella data il mezzo non puo' fare i servizi che chiedono quell'uso.",
              "L'abilitazione {tipo} della persona {persona} scade il {data}, dentro il periodo del pacchetto: dopo quella data "
              "non puo' guidare i mezzi che la richiedono.",
              "L'autorizzazione del committente {committente} della persona {persona} scade il {data}, dentro il periodo del "
              "pacchetto: dopo quella data non puo' guidare nei servizi che la richiedono."},
             {{1, PE}, {2, PE}},
             {{1, "Un'abilitazione o un'autorizzazione della persona {persona} scade dentro il periodo del pacchetto (dati "
                  "personali: riservati)."},
              {2, "Un'abilitazione o un'autorizzazione della persona {persona} scade dentro il periodo del pacchetto (dati "
                  "personali: riservati)."}}},
            {Check::FileTooBig, "K-CTR-053", E, N, "File troppo grande",
             {"Il file e' piu' grande di {massimo} MB: e' certamente un errore (un file sbagliato o di un altro programma) e "
              "non e' stato letto."}},
            {Check::VehicleWithoutUse, "K-CTR-051", A, N, "Mezzo senza l'uso della carta di circolazione",
             {"Il mezzo {mezzo} non ha l'uso della carta di circolazione: con le norme {norme} l'uso richiesto dai servizi e i "
              "requisiti di guida che dipendono dall'uso non si possono controllare."}},
            {Check::CompanyWithoutNorms, "K-CTR-052", A, N, "Azienda senza le norme del paese",
             {"L'azienda {azienda} non indica le norme del paese (aziende.json): usi dei mezzi, abilitazioni e requisiti di guida "
              "dei suoi dati non si possono controllare."}},
            // Turni (K-008)
            {Check::ShiftPartInvalid, "K-CTR-054", E, N, "Pezzo di corsa che non si trova nella corsa",
             {"Nel turno {turno} il pezzo della corsa {corsa} comincia o finisce a {luogo}, dove la corsa non passa.",
              "Nel turno {turno} il pezzo della corsa {corsa} comincia o finisce a {luogo}, dove la corsa passa piu' volte: "
              "scrivere anche l'orario del passaggio.",
              "Nel turno {turno} il pezzo della corsa {corsa} finisce a {luogo} prima di cominciare (o nello stesso passaggio)."}},
            {Check::ShiftItemsOrder, "K-CTR-055", E, N, "Corse e attivita' di un turno fuori ordine o sovrapposte",
             {"Nel turno {turno} un elemento comincia alle {orario}, prima dell'elemento precedente ({precedente}): corse e "
              "attivita' vanno scritte in ordine di orario.",
              "Nel turno {turno} un elemento comincia alle {orario}, prima che finisca il precedente ({fine}), {giorni}."}},
            {Check::ShiftVehicleInconsistent, "K-CTR-056", E, N, "Mezzo del turno che non va con il suo ruolo",
             {"Il turno {turno} e' da autista e ha delle corse, ma il mezzo e' \"nessuno\".",
              "Il turno {turno} e' da assistente o da secondo autista: il mezzo deve essere \"nessuno\" (e' quello del turno "
              "dell'autista).",
              "Il turno {turno} usa il mezzo abituale della persona, ma {persona} non ha un mezzo abituale, {giorni}."}},
            {Check::RotationMalformed, "K-CTR-057", E, N, "Rotazione scritta in modo incoerente",
             {"Nella rotazione {rotazione} la riga di {persona} ha {passi} passi, ma il ciclo ne ha {lunghezza}.",
              "Nella rotazione {rotazione} la persona {persona} compare in piu' righe.",
              "La rotazione {rotazione} ha i passi di un mese, ma parte il {partenza}: deve partire il primo giorno di un mese."}},
            {Check::AssignmentOnDayWithoutShift, "K-CTR-058", E, N, "Assegnazione in un giorno in cui il turno non c'e'",
             {"L'assegnazione del turno {turno} il {data} e' fuori dal periodo del pacchetto.",
              "L'assegnazione del turno {turno} il {data} e' in un giorno in cui il turno non c'e' (calendario del turno, o nessuna "
              "corsa e attivita' quel giorno)."}},
            {Check::ShiftAtShelterNever, "K-CTR-059", E, N, "Turno in un ricovero esterno con l'impostazione \"mai\"",
             {"Il turno {turno} comincia o finisce a {luogo}, un ricovero esterno, ma l'azienda {azienda} vuole i mezzi sempre in "
              "rimessa (ricovero vicino a casa: mai)."}},
            {Check::PeriodTooLongForShifts, "K-CTR-060", E, N, "Periodo del pacchetto troppo lungo per i turni",
             {"Il periodo del pacchetto dura {giorni} giorni: con i turni al massimo {massimo} (tre anni). I controlli giorno per "
              "giorno sui turni non sono stati fatti."}},
            {Check::TripPartsGap, "K-CTR-061", E, N, "Corsa divisa in pezzi con un buco",
             {"La corsa {corsa} e' divisa in pezzi tra i turni, ma nessun turno la fa da {da} a {a}, {giorni}."}},
            {Check::TripInTwoShifts, "K-CTR-062", E, N, "Stessa corsa o pezzo di corsa in due turni nello stesso giorno",
             {"La corsa {corsa} (o una sua parte) e' sia nel turno {turno} sia nel turno {altro}, {giorni}."}},
            {Check::PersonOverlap, "K-CTR-063", E, N, "Persona in due turni che si sovrappongono",
             {"La persona {persona} e' nel turno {turno} e nel turno {altro}, che si sovrappongono, {giorni}.",
              "La persona {persona} e' nel turno {turno}, che si sovrappone al turno {altro} del giorno prima, "
              "a cavallo della mezzanotte, {giorni}."}},
            {Check::VehicleOverlap, "K-CTR-064", E, N, "Mezzo in due turni che si sovrappongono",
             {"Il mezzo {mezzo} e' nel turno {turno} e nel turno {altro}, che si sovrappongono, {giorni}.",
              "Il mezzo {mezzo} e' nel turno {turno}, che si sovrappone al turno {altro} del giorno prima, a "
              "cavallo della mezzanotte, {giorni}."}},
            {Check::RotationTwoPersons, "K-CTR-065", E, N, "Due persone nello stesso turno nello stesso giorno",
             {"Le rotazioni danno il turno {turno} sia a {persona} sia a {altra}, {giorni}."}},
            {Check::TwoAssignmentsSameShift, "K-CTR-066", E, N, "Due servizi fissi o due assegnazioni del giorno sullo stesso turno",
             {"Il turno {turno} ha due servizi fissi nello stesso giorno (l'altro e' {altro}), {giorni}.",
              "Il turno {turno} ha due assegnazioni il {data}: va scritta una sola, con la persona, il mezzo o tutti e due."}},
            {Check::DayAssignmentAgainstFact, "K-CTR-067", E, N, "Assegnazione del singolo giorno contro un fatto",
             {"L'assegnazione del {data} da' il turno {turno} a {persona}, che quel giorno e' assente ({tipo}).",
              "L'assegnazione del {data} da' il turno {turno} a {persona}, che non e' disponibile in quegli orari ({orari}).",
              "L'assegnazione del {data} da' il turno {turno} a {persona}, ma il suo prestito all'azienda {azienda} non vale quel "
              "giorno.",
              "L'assegnazione del {data} da' il turno {turno} a {persona}, ma quel giorno l'abilitazione {tipo} e' scaduta.",
              "L'assegnazione del {data} da' il turno {turno} a {persona}, ma quel giorno l'autorizzazione del committente {tipo} "
              "e' scaduta.",
              "L'assegnazione del {data} mette il mezzo {mezzo} nel turno {turno}, ma quel giorno il mezzo e' in fermo ({tipo}).",
              "L'assegnazione del {data} mette il mezzo {mezzo} nel turno {turno}, ma quel giorno non vale la sua autorizzazione "
              "all'uso {tipo} (distrazione) che i servizi del turno chiedono.",
              "L'assegnazione del {data} mette il mezzo {mezzo} nel turno {turno}, ma quel giorno non vale il suo prestito "
              "all'azienda {tipo}."},
             {{0, PE}, {1, PE}, {3, PE}, {4, PE}},
             {{0, "L'assegnazione del {data} da' il turno {turno} a {persona}, che quel giorno non puo' farlo (dati personali: "
                  "riservati)."},
              {1, "L'assegnazione del {data} da' il turno {turno} a {persona}, che quel giorno non puo' farlo (dati personali: "
                  "riservati)."},
              {3, "L'assegnazione del {data} da' il turno {turno} a {persona}, che quel giorno non puo' farlo (dati personali: "
                  "riservati)."},
              {4, "L'assegnazione del {data} da' il turno {turno} a {persona}, che quel giorno non puo' farlo (dati personali: "
                  "riservati)."}}},
            {Check::DriverWithoutLicence, "K-CTR-068", E, PE, "Autista senza l'abilitazione o l'autorizzazione richiesta",
             {"Nel turno {turno} la persona {persona} guida il mezzo {mezzo}, ma non ha le abilitazioni richieste dalle norme "
              "(serve una di: {alternative}), {giorni}.",
              "Nel turno {turno} la persona {persona} guida per il servizio {servizio}, che chiede un'autorizzazione del "
              "committente {committente}, ma non ce l'ha, {giorni}."},
             {},
             {{0, "Nel turno {turno} la persona {persona} guida il mezzo {mezzo} senza un'abilitazione richiesta dalle norme "
                  "(dati personali: riservati), {giorni}."},
              {1, "Nel turno {turno} la persona {persona} guida per il servizio {servizio} senza l'autorizzazione del committente "
                  "{committente}, {giorni}."}}},
            {Check::VehicleWithoutUseForService, "K-CTR-069", E, N, "Mezzo senza l'uso richiesto dal servizio",
             {"Nel turno {turno} il mezzo {mezzo} (uso {uso}) fa il servizio {servizio}, che chiede l'uso {usi}, e non ha "
              "un'autorizzazione a quell'uso (distrazione), {giorni}."}},
            {Check::PairingFixedViolated, "K-CTR-070", E, N, "Turno ricorrente contro l'abbinamento autista-mezzo fisso",
             {"Nel turno {turno} la persona {persona} guida il mezzo {mezzo}, ma l'azienda ha l'abbinamento fisso e il suo mezzo "
              "e' un altro, {giorni}.",
              "Nel turno {turno} la persona {persona} guida il mezzo {mezzo}, ma l'azienda ha l'abbinamento fisso e la persona non "
              "ha un mezzo abituale, {giorni}."}},
            {Check::PersonWithoutCompetence, "K-CTR-071", E, PA, "Persona senza una competenza richiesta",
             {"Nel turno {turno} la persona {persona} non ha la competenza {competenza}, richiesta dal turno o dal servizio, {giorni}."},
             {},
             {{0, "Nel turno {turno} la persona {persona} non ha una competenza richiesta dal turno o dal servizio (dati riservati), "
                  "{giorni}."}}},
            {Check::VehicleAgainstConstraint, "K-CTR-072", E, N, "Mezzo usato contro il suo vincolo di destinazione",
             {"Nel turno {turno} il mezzo {mezzo} fa il servizio {servizio}, che il suo vincolo di destinazione non ammette, {giorni}."}},
            {Check::OtherCompanyWithoutLoan, "K-CTR-073", E, N, "Persona o mezzo di un'altra azienda senza prestito dichiarato",
             {"Il turno {turno} e' dell'azienda {azienda}, ma la persona {persona} e' di un'altra azienda e non ha un prestito a "
              "{azienda}, {giorni}.",
              "Il turno {turno} e' dell'azienda {azienda}, ma il mezzo {mezzo} e' di un'altra azienda e non ha un prestito a "
              "{azienda}, {giorni}."}},
            {Check::BlockedTripOtherVehicle, "K-CTR-074", E, N, "Corsa bloccata su un mezzo e fatta con un altro",
             {"La corsa {corsa} e' bloccata sul mezzo {mezzo} (blocco {blocco}), ma il turno {turno} la fa con il mezzo {altro}, "
              "{giorni}."}},
            {Check::IncompatibleBlocks, "K-CTR-075", E, N, "Due blocchi incompatibili sulla stessa corsa",
             {"La corsa {corsa} e' bloccata sul mezzo {mezzo} (blocco {blocco}) e sul mezzo {altro_mezzo} (blocco {altro}) in "
              "periodi che si sovrappongono."}},
            {Check::PersonRoleMismatch, "K-CTR-076", E, PE, "Persona con un ruolo diverso da quello del turno",
             {"Il turno {turno} e' da autista, ma la persona {persona} non e' autista, {giorni}.",
              "Il turno {turno} e' da assistente, ma la persona {persona} non e' assistente, {giorni}."},
             {},
             {{0, "Il turno {turno} chiede un ruolo che la persona {persona} non ha (dati personali: riservati), {giorni}."},
              {1, "Il turno {turno} chiede un ruolo che la persona {persona} non ha (dati personali: riservati), {giorni}."}}},
            {Check::ShiftUncovered, "K-CTR-077", A, N, "Turno scoperto",
             {"Il turno {turno} e' scoperto {giorni}: nessuna rotazione, servizio fisso o assegnazione del singolo giorno lo "
              "assegna a una persona."}},
            {Check::RecurringShiftPersonFact, "K-CTR-078", A, N, "Turno ricorrente scoperto per un fatto con le date",
             {"Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} e' assente ({tipo}). Rimedio: un'assegnazione "
              "del singolo giorno.",
              "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non e' disponibile in quegli orari ({orari}). "
              "Rimedio: un'assegnazione del singolo giorno.",
              "Il turno {turno} e' scoperto {giorni}: il prestito della persona prevista {persona} all'azienda {azienda} non vale. "
              "Rimedio: un'assegnazione del singolo giorno.",
              "Il turno {turno} e' scoperto {giorni}: l'abilitazione {tipo} della persona prevista {persona} e' scaduta. Rimedio: "
              "un'assegnazione del singolo giorno.",
              "Il turno {turno} e' scoperto {giorni}: l'autorizzazione del committente {tipo} della persona prevista {persona} e' "
              "scaduta. Rimedio: un'assegnazione del singolo giorno.",
              // K-014: senza i dati particolari, se il pacchetto ha requisiti che dipendono dal tipo di servizio (riservatezza.hpp).
              "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo; il motivo e' riservato, perche' "
              "puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari). Rimedio: un'assegnazione del "
              "singolo giorno.",
              // K-017: lo stesso per chi non puo' aprire i dati particolari (il testo della giornata).
              "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo; il motivo non e' verificato "
              "(servono i dati particolari, che l'utente non puo' aprire). Rimedio: un'assegnazione del singolo giorno."},
             {{0, PE}, {1, PE}, {3, PE}, {4, PE}},
             {{0, "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo (dati personali: riservati). "
                  "Rimedio: un'assegnazione del singolo giorno."},
              {1, "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo (dati personali: riservati). "
                  "Rimedio: un'assegnazione del singolo giorno."},
              {3, "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo (dati personali: riservati). "
                  "Rimedio: un'assegnazione del singolo giorno."},
              {4, "Il turno {turno} e' scoperto {giorni}: la persona prevista {persona} non puo' farlo (dati personali: riservati). "
                  "Rimedio: un'assegnazione del singolo giorno."}}},
            {Check::RecurringShiftVehicleFact, "K-CTR-079", A, N, "Turno ricorrente senza mezzo per un fatto con le date",
             {"Il turno {turno} e' senza mezzo {giorni}: il mezzo {mezzo} e' in fermo ({tipo}). Rimedio: un'assegnazione del "
              "singolo giorno con un altro mezzo.",
              "Il turno {turno} e' senza mezzo {giorni}: l'autorizzazione del mezzo {mezzo} all'uso {tipo} (distrazione) non vale. "
              "Rimedio: un'assegnazione del singolo giorno con un altro mezzo.",
              "Il turno {turno} e' senza mezzo {giorni}: il prestito del mezzo {mezzo} all'azienda {tipo} non vale. Rimedio: "
              "un'assegnazione del singolo giorno con un altro mezzo.",
              // K-014: senza i dati particolari, se il pacchetto ha requisiti che dipendono dal tipo di servizio (riservatezza.hpp).
              "Il turno {turno} e' senza mezzo {giorni}: il mezzo previsto {mezzo} non puo' farlo; il motivo e' riservato, perche' "
              "puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari). Rimedio: un'assegnazione del "
              "singolo giorno con un altro mezzo.",
              // K-017: lo stesso per chi non puo' aprire i dati particolari (il testo della giornata).
              "Il turno {turno} e' senza mezzo {giorni}: il mezzo previsto {mezzo} non puo' farlo; il motivo non e' verificato "
              "(servono i dati particolari, che l'utente non puo' aprire). Rimedio: un'assegnazione del singolo giorno con un altro "
              "mezzo."}},
            {Check::TripWithoutShift, "K-CTR-080", A, N, "Corsa senza turno",
             {"La corsa {corsa} non e' in nessun turno da autista {giorni}."}},
            {Check::PreferenceNotRespected, "K-CTR-081", A, PE, "Preferenza di una persona non rispettata",
             {"Il turno {turno} non rispetta una preferenza della persona {persona}, {giorni}.",
              "L'assegnazione del singolo giorno del turno {turno} non rispetta una preferenza della persona {persona}, {giorni} "
              "(la scelta dell'utente vince)."}},
            {Check::PairingNotRespected, "K-CTR-082", A, N, "Abbinamento autista-mezzo non rispettato",
             {"Nel turno {turno} la persona {persona} guida il mezzo {mezzo}, non il suo mezzo abituale (abbinamento preferito), "
              "{giorni}.",
              "Nel turno {turno} la persona {persona} guida il mezzo {mezzo} e non ha un mezzo abituale (abbinamento preferito), "
              "{giorni}.",
              "Un'assegnazione del singolo giorno mette la persona {persona} sul mezzo {mezzo} nel turno {turno}, contro "
              "l'abbinamento fisso dell'azienda (la scelta dell'utente vince), {giorni}.",
              "Un'assegnazione del singolo giorno mette la persona {persona}, che non ha un mezzo abituale, sul mezzo {mezzo} nel "
              "turno {turno}, contro l'abbinamento fisso dell'azienda (la scelta dell'utente vince), {giorni}."}},
            {Check::ShiftVehicleToAssign, "K-CTR-083", A, N, "Turno con il mezzo da assegnare",
             {"Il turno {turno} ha il mezzo da assegnare {giorni}."}},
            {Check::PersonWithoutShifts, "K-CTR-084", A, N, "Persona senza turni",
             {"La persona {persona} non fa nessun turno nel periodo del pacchetto."}},
            {Check::VehicleNeverUsed, "K-CTR-085", A, N, "Mezzo mai usato che non e' di scorta",
             {"Il mezzo {mezzo} non e' in nessun turno nel periodo del pacchetto e non e' segnato come mezzo di scorta."}},
            {Check::EscortWithoutPerson, "K-CTR-086", A, N, "Corsa con l'assistente dell'azienda senza persona assegnata",
             {"Nel turno {turno} la corsa {corsa} ha l'assistente fornito dall'azienda, ma nessun turno da assistente con una "
              "persona la copre, {giorni}."}},
            {Check::EscortProviderDiffers, "K-CTR-087", A, N, "Assistente fornito da chi il contratto non dice",
             {"Nel turno {turno} l'assistente della corsa {corsa} e' dell'azienda, ma il contratto {contratto} dice che lo fornisce "
              "il committente, {giorni}.",
              "Nel turno {turno} l'assistente della corsa {corsa} e' del committente, ma il contratto {contratto} dice che lo "
              "fornisce l'azienda, {giorni}.",
              "Il turno da assistente {turno} copre la corsa {corsa}, ma il contratto {contratto} dice che l'assistente lo fornisce "
              "il committente, {giorni}."}},
            // Lettura blindata (K-009)
            {Check::NotRegularFile, "K-CTR-088", E, N, "Non e' un file normale",
             {"Al posto del file c'e' qualcosa che non e' un file normale (un dispositivo del sistema, una \"pipe\" o "
              "simili): non e' stato letto. Mettere al suo posto il file di dati."}},
            {Check::LinkOutsideFolder, "K-CTR-089", E, N, "Collegamento a un file fuori dalla cartella del pacchetto",
             {"Il file e' un collegamento a un file che sta fuori dalla cartella del pacchetto: non e' stato letto. Copiare il "
              "file dentro la cartella del pacchetto."}},
            {Check::DirectoryInsteadOfFile, "K-CTR-090", E, N, "Cartella al posto di un file del pacchetto",
             {"C'e' una cartella che si chiama {file}, come un file del pacchetto: il file non e' stato letto. Togliere o "
              "rinominare la cartella e mettere al suo posto il file."}},
            // Cassaforte dei dati personali (K-010)
            {Check::VaultMissing, "K-CTR-091", E, N, "Manca la cassaforte",
             {"Il manifesto dice che il pacchetto ha una cassaforte, ma il file cassaforte.kzc non c'e': i dati personali e "
              "particolari mancano (es. cartella copiata a meta'). Rimettere il file della cassaforte preso dalla stessa copia "
              "del pacchetto."}},
            {Check::VaultUndeclared, "K-CTR-092", E, N, "Cassaforte non dichiarata nel manifesto",
             {"Nella cartella c'e' il file della cassaforte (cassaforte.kzc), ma il manifesto non la dichiara (\"cassaforte\": "
              "false o manifesto della versione 1): il manifesto e' di un'altra copia del pacchetto, e i dati personali e "
              "particolari non si leggono. Rimettere il manifesto di questa copia."}},
            {Check::VaultGenerationMismatch, "K-CTR-093", E, N, "Cassaforte e file normali di chiusure diverse",
             {"Il manifesto e' della chiusura numero {manifesto}, la cassaforte della chiusura numero {cassaforte}: i file "
              "normali e la cassaforte vengono da copie diverse del pacchetto (es. una copia vecchia rimessa al suo posto, o "
              "una richiusura interrotta). Rimettere la copia giusta, o rifare la richiusura (kzero richiudi)."}},
            {Check::VaultValueOrphan, "K-CTR-094", E, N, "Valore della cassaforte senza il suo elemento",
             {"Un valore personale della cassaforte per {file} non trova il suo elemento ({elemento}): l'elemento e' stato tolto "
              "o cambiato nei file normali dopo la chiusura. Il valore non e' stato messo da nessuna parte. Rimettere "
              "l'elemento com'era, oppure correggere i dati con un'uscita in chiaro e una richiusura (kzero esporta, kzero "
              "richiudi).",
              "Un valore particolare della cassaforte per {file} non trova il suo elemento ({elemento}): l'elemento e' stato "
              "tolto o cambiato nei file normali dopo la chiusura. Il valore non e' stato messo da nessuna parte. Rimettere "
              "l'elemento com'era, oppure correggere i dati con un'uscita in chiaro e una richiusura (kzero esporta, kzero "
              "richiudi).",
              "Un valore personale della cassaforte per {file} trova piu' elementi uguali ({elemento}): non si sa a quale "
              "va. Il valore non e' stato messo da nessuna parte. Correggere i dati con un'uscita in chiaro e una "
              "richiusura (kzero esporta, kzero richiudi).",
              "Un valore particolare della cassaforte per {file} trova piu' elementi uguali ({elemento}): non si sa a quale "
              "va. Il valore non e' stato messo da nessuna parte. Correggere i dati con un'uscita in chiaro e una "
              "richiusura (kzero esporta, kzero richiudi)."},
             {{1, PA}, {3, PA}}},
            {Check::VaultValueConflict, "K-CTR-095", E, N, "Valore sia nella cassaforte sia in chiaro",
             {"Un valore personale di {file} c'e' sia nella cassaforte sia in chiaro nel file normale: non si sa quale vale. "
              "Togliere il valore in chiaro, oppure correggere i dati con un'uscita in chiaro e una richiusura (kzero "
              "esporta, kzero richiudi).",
              "Un valore particolare di {file} c'e' sia nella cassaforte sia in chiaro nel file normale: non si sa quale vale. "
              "Togliere il valore in chiaro, oppure correggere i dati con un'uscita in chiaro e una richiusura (kzero "
              "esporta, kzero richiudi)."},
             {{1, PA}}},
            {Check::ClearPersonalData, "K-CTR-096", A, N, "Dati personali o particolari in chiaro",
             {"Il pacchetto contiene {personali} valori personali e {particolari} particolari in chiaro e il manifesto non dice "
              "\"dati_inventati\": se sono dati veri, vanno chiusi nella cassaforte (kzero chiudi), e poi la cartella in chiaro "
              "va cancellata.",
              "Nei file normali, accanto alla cassaforte, ci sono {personali} valori personali e {particolari} particolari in "
              "chiaro (es. scritti dopo la chiusura): vanno messi nella cassaforte con un'uscita in chiaro e una richiusura "
              "(kzero esporta, kzero richiudi)."}},
            {Check::RetentionExpired, "K-CTR-097", A, N, "Data di conservazione dei dati passata",
             {"La data di conservazione dei dati personali e particolari della cassaforte ({data}) e' passata: se i dati non "
              "servono piu', cancellare la cassaforte (kzero cancella); se c'e' un motivo per tenerli, scrivere una data nuova "
              "(kzero conservazione)."}},
            {Check::KeysFromEnvelope, "K-CTR-098", A, N, "Password da cambiare: chiavi nuove ricevute in una busta",
             {"Le chiavi della cassaforte sono state rifatte (un utente e' stato tolto) e l'utente {utente} le ha ricevute in "
              "una busta, che si apre con la sua password: se l'utente tolto la conosceva, potrebbe aprire anche la cassaforte "
              "nuova. Cambiare la password (kzero password): finche' non si cambia, ogni apertura lo ricorda."}},
            {Check::UserRemovedPasswords, "K-CTR-099", A, N, "Utente tolto: password da cambiare",
             {"L'utente {tolto} e' stato tolto e le chiavi sono state rifatte. Se conosceva la password di un altro utente "
              "(scritta, detta, uguale a un'altra), con quella potrebbe aprire anche la cassaforte nuova: l'utente {utente} "
              "cambi subito la sua (kzero password). Agli altri il programma lo ricorda a ogni apertura, finche' non la "
              "cambiano (K-CTR-098)."}},
            {Check::PasswordWrittenByOther, "K-CTR-100", A, N, "Password scritta da un altro utente",
             {"L'utente {nuovo} e' stato aggiunto con una password scritta dall'utente {chi}: {nuovo} la cambi al primo uso "
              "(kzero password), cosi' la conosce solo chi la usa.",
              "La password nuova dell'utente {nuovo} l'ha scritta l'utente {chi}: {nuovo} la cambi al primo uso (kzero "
              "password), cosi' la conosce solo chi la usa."}},
            // Contenuto: avvisi
            {Check::PlaceWithoutCoordinates, "K-CTR-035", A, N, "Luogo senza coordinate",
             {"Il luogo {luogo} non ha le coordinate: serviranno al calcolo delle distanze."}},
            {Check::DwellTimesUndefined, "K-CTR-036", A, N, "Tempi di sosta non definiti",
             {"Il pacchetto non ha i tempi di sosta (file tempi_sosta.json): serviranno al calcolo.",
              "I tempi di sosta sono incompleti (parte fissa, salita e discesa per studenti, infanzia e disabili, "
              "scarico a scuola): serviranno al calcolo."}},
            {Check::MaxRideUndefined, "K-CTR-037", A, N, "Durata massima a bordo non definita",
             {"Per il gruppo {gruppo} del servizio {servizio} nessuno fissa la durata massima a bordo (scuola, servizio, "
              "contratto o regolamento): servira' al calcolo."}},
            {Check::StopNeverUsed, "K-CTR-038", A, N, "Fermata mai usata",
             {"La fermata {luogo} non e' usata da nessuna corsa e da nessuna domanda."}},
            {Check::ServiceWithoutTrips, "K-CTR-039", A, N, "Servizio senza corse", {"Nessuna corsa soddisfa il servizio {servizio}."}},
            {Check::TripWithoutService, "K-CTR-040", A, N, "Corsa che non soddisfa nessun servizio",
             {"La corsa {corsa} non soddisfa nessun servizio."}},
            {Check::GroupWithoutPassengers, "K-CTR-041", A, N, "Gruppo con zero passeggeri",
             {"Il gruppo {gruppo} del servizio {servizio} non ha passeggeri."}},
            {Check::DemandDiffersFromTrips, "K-CTR-042", A, N, "Domanda diversa dalle persone delle corse",
             {"Gruppo {gruppo}, fermata {luogo}: le persone che salgono secondo la domanda ({domanda}) non corrispondono "
              "a quelle caricate dalle corse del calendario {calendario} ({corse}).",
              "Gruppo {gruppo}, fermata {luogo}: le persone che scendono secondo la domanda ({domanda}) non corrispondono "
              "a quelle scaricate dalle corse del calendario {calendario} ({corse}).",
              "Gruppo {gruppo}: le corse del calendario {calendario} fanno salire o scendere persone a {luogo} ({corse}), "
              "che non e' tra le fermate della domanda."}},
            {Check::TransferVerbalOnly, "K-CTR-043", A, N, "Punto di trasbordo autorizzato a voce, senza documento",
             {"Il punto di trasbordo {luogo} e' autorizzato solo a voce: manca il documento."}},
            {Check::VehicleWithoutCosts, "K-CTR-044", A, N, "Mezzo senza costo fisso giornaliero o senza costo al km",
             {"Il mezzo {mezzo} non ha il costo fisso giornaliero.", "Il mezzo {mezzo} non ha il costo al km.",
              "Il mezzo {mezzo} non ha ne' il costo fisso giornaliero ne' il costo al km."}},
            {Check::CompanyWithoutVehicles, "K-CTR-045", A, N, "Azienda senza mezzi", {"L'azienda {azienda} non ha mezzi nel pacchetto."}},
            {Check::ContractWithoutRegulation, "K-CTR-046", A, N, "Contratto senza regolamento valido per una parte del periodo",
             {"Il regolamento {regolamento} non vale per una parte del periodo del contratto {contratto}: dal {dal} al {al}."}},
        };
        aggiungi_orari(c);
        aggiungi_testi_liberi(c);
        aggiungi_elenco(c);
        aggiungi_schede(c);
        aggiungi_punti(c);
        aggiungi_storia_dei_turni(c);
        aggiungi_posti(c);
        aggiungi_schede_ditta(c);
        aggiungi_linee(c);
        aggiungi_schede_persona(c);
        aggiungi_finestre(c);
        aggiungi_case(c);
        aggiungi_legami(c);
        // Controlli che usano dati personali o particolari per giudicare altro (K-010, "non verificato" per chi non li puo'
        // aprire). P = personali, Q = particolari.
        struct Richiede {
            bool personali, particolari;
        };
        const Richiede P{true, false}, Q{false, true}, PQ{true, true};
        // Il piano del giorno (turni.hpp: chi fa ogni turno e con quale mezzo) toglie la persona o il mezzo per un fatto con le
        // date: assenze, disponibilita', abilitazioni e autorizzazioni scadute (dati personali), usi del mezzo e
        // autorizzazioni richiesti per tipo di servizio (dato particolare). Tutti i controlli fatti sulla persona o sul mezzo
        // del piano richiedono quindi i dati personali. K-017: non piu' quelli particolari: con il tipo non noto il piano dice
        // cosa e' certo e cosa non e' verificato, e i controlli dei turni (T, piu' sotto) mostrano solo i problemi certi.
        const std::map<Check, Richiede> richiede = {
            {Check::NumbersOnlyPersonalData, PQ},     // la presenza di dati personali (anche quelli legati a luoghi sensibili)
            // K-018: i nomi delle persone e delle case (dati personali; quelli legati a un luogo sensibile si decifrano solo con
            // tutti e due i permessi). Tutti e due sempre (scelta del supervisore del 12/11): nessuna deduzione dai falsi allarmi.
            {Check::NameInCommonText, PQ},
            // K-019: i nomi degli utenti dell'elenco (dati personali; legati a un luogo sensibile: tutti e due i permessi).
            {Check::ListHomonymsInList, PQ},
            // K-021: la regola dell'assistente a bordo puo' dipendere dal tipo del servizio e del gruppo (dati particolari).
            {Check::CardEscortMissing, Q},
            // K-032: le deroghe (dati particolari) decidono se un orario della ditta fuori dalla regola e' ammesso, e se una deroga serve.
            {Check::WindowCompanyOutsideRule, Q},
            {Check::WindowDerogationUseless, Q},
            // K-024: il numero dei disabili (copia della scheda) e il tipo del servizio, tutti e due particolari.
            {Check::CardDisabledMismatch, Q},
            {Check::DisabledCountMismatch, Q},
            // K-028: la casella "Attrezzato" della copia della scheda (dato particolare).
            {Check::SeatsWheelchairs, Q},
            // K-031: i nomi delle persone delle schede (personali e legati: tutti e due i permessi) e le eccezioni alla consegna
            // (particolari).
            {Check::PersonMaybeSame, PQ},
            {Check::PersonNameDiffers, PQ},
            {Check::PersonDeliveryEnding, Q},
            {Check::PlaceWithoutCoordinates, PQ},     // le coordinate dei luoghi privati (le case legate: tutti e due i permessi)
            // K-033: l'indirizzo delle case e dei punti privati delle persone (legati: tutti e due i permessi); il documento dei punti e le
            // eccezioni alla consegna (particolari).
            {Check::HomeToComplete, PQ},
            {Check::HomeAddressDiffers, PQ},
            {Check::BoardingDocumentMissing, Q},
            {Check::BoardingDocumentRequired, Q},
            {Check::DeliveryNeverValid, Q},
            {Check::LinkEscortMissing, Q},        // l'accompagnatore della scheda persona
            {Check::DwellTimesUndefined, Q},          // chi viaggia (tipi dei gruppi)
            {Check::MaxRideUndefined, Q},             // regole dei regolamenti per tipo di servizio e di gruppo
            {Check::AssistantNotRequested, Q},        // esigenze dei passeggeri
            {Check::ExpiresInPeriod, P},              // scadenze delle abilitazioni delle persone
            {Check::CompanyWithoutNorms, P},          // abilitazioni delle persone
            // Sul piano del giorno:
            {Check::ShiftVehicleInconsistent, P},     // mezzo abituale della persona del giorno
            {Check::PersonOverlap, P},
            {Check::VehicleOverlap, P},
            {Check::DayAssignmentAgainstFact, P},
            {Check::DriverWithoutLicence, P},
            {Check::VehicleWithoutUseForService, P},
            {Check::PairingFixedViolated, P},
            {Check::PersonWithoutCompetence, PQ},     // anche competenze delle persone e competenze richieste (particolari)
            {Check::VehicleAgainstConstraint, P},
            {Check::OtherCompanyWithoutLoan, P},
            {Check::BlockedTripOtherVehicle, P},
            {Check::PersonRoleMismatch, P},
            {Check::RecurringShiftPersonFact, P},
            {Check::RecurringShiftVehicleFact, P},
            {Check::PreferenceNotRespected, P},
            {Check::PairingNotRespected, P},
            {Check::ShiftVehicleToAssign, P},
            {Check::PersonWithoutShifts, P},
            {Check::CancelledOverlap, P},       // K-048: chi fa il turno, e dove altro e'
            {Check::ShiftVehicleJump, P},       // K-047: con il mezzo abituale conta chi fa il turno
            {Check::VehicleNeverUsed, P},
            {Check::EscortWithoutPerson, P},
            {Check::EscortProviderDiffers, P},
            // Orari di lavoro (K-011): il piano del giorno, e quale legge vale per la persona (rapporto e contratto collettivo,
            // dati personali; tipo di servizio della corsa, dato particolare).
            {Check::PartialVerification, PQ},
            {Check::EmployeeWithoutLaw, PQ},
            {Check::UntreatedLawCase, PQ},
            {Check::DaysNearLimit, PQ},
            {Check::LawWorkViolated, PQ},
            {Check::LawWorkToConfirm, PQ},
            {Check::LawOvertime, PQ},
            {Check::LawDrivingViolated, PQ},
            {Check::LawDrivingToConfirm, PQ},
            {Check::LawDailyRestViolated, PQ},
            {Check::LawDailyRestToConfirm, PQ},
            {Check::LawWeeklyRestViolated, PQ},
            {Check::LawWeeklyRestToConfirm, PQ},
            {Check::ContractHoursExceeded, PQ},
            {Check::ContractHoursToConfirm, PQ},
            {Check::ChoiceLimitViolated, PQ},
            {Check::ChoiceNotRespected, PQ},
            {Check::ReturnNotJustifiedLimit, PQ},
            {Check::ReturnNotJustified, PQ},
            {Check::ReturnNotJudged, PQ},
            // Modo delle corse (K-011 aggiunta 1): la scelta per tipo di servizio (dato particolare) e quale legge vale.
            {Check::ChosenRegimeLimit, PQ},
            {Check::ChosenRegimeNotRespected, PQ},
            {Check::ModeForcedRisk, PQ},
            {Check::ModeOutNotValid, PQ},
            {Check::ModeMixed, PQ},
            {Check::ModeForcedUseless, PQ},     // K-011 aggiunta 2: dal calcolo degli orari
            {Check::ModeDeclaredUseless, PQ},
        };
        for (DefinizioneControllo& d : c) {
            const auto it = richiede.find(d.controllo);
            if (it == richiede.end()) continue;
            d.richiede_personali = it->second.personali;
            d.richiede_particolari = it->second.particolari;
        }
        // K-017: i controlli dei turni sul piano del giorno che senza i dati particolari si fanno lo stesso (DefinizioneControllo::
        // turni). Non K-CTR-071: le competenze sono dati particolari, il controllo resta non verificato.
        for (DefinizioneControllo& d : c)
            for (const Check t : {Check::ShiftVehicleInconsistent, Check::PersonOverlap, Check::VehicleOverlap, Check::DayAssignmentAgainstFact,
                                  Check::DriverWithoutLicence, Check::VehicleWithoutUseForService, Check::PairingFixedViolated,
                                  Check::VehicleAgainstConstraint, Check::OtherCompanyWithoutLoan, Check::BlockedTripOtherVehicle,
                                  Check::PersonRoleMismatch, Check::RecurringShiftPersonFact, Check::RecurringShiftVehicleFact,
                                  Check::PreferenceNotRespected, Check::PairingNotRespected, Check::ShiftVehicleToAssign,
                                  Check::PersonWithoutShifts, Check::VehicleNeverUsed, Check::EscortWithoutPerson, Check::EscortProviderDiffers,
                                  Check::ShiftVehicleJump, Check::CancelledOverlap})
                if (d.controllo == t) {
                    if (!d.richiede_personali || d.richiede_particolari) throw std::logic_error("controllo dei turni con i requisiti sbagliati");
                    d.turni = true;
                }
        // K-014: controlli sui turni che possono nascere da un requisito che dipende dal tipo di servizio (kind_requirements,
        // turni.hpp): l'autorizzazione del committente (K-CTR-068, e scaduta su un'assegnazione del giorno: K-CTR-067), gli usi
        // dei mezzi (K-CTR-069, e un'autorizzazione all'uso che non vale su un'assegnazione del giorno: K-CTR-067), il vincolo
        // di destinazione che nomina tipi di servizio (K-CTR-072). Il nucleo lo dice problema per problema (by_service_kind).
        for (DefinizioneControllo& d : c)
            if (d.controllo == Check::DayAssignmentAgainstFact || d.controllo == Check::DriverWithoutLicence ||
                d.controllo == Check::VehicleWithoutUseForService || d.controllo == Check::VehicleAgainstConstraint)
                d.dal_tipo = true;
        std::sort(c.begin(), c.end(), [](const DefinizioneControllo& a, const DefinizioneControllo& b) { return a.codice < b.codice; });
        return c;
    }();
    return catalogo;
}

bool verificabile(const DefinizioneControllo& d, const kzero::Problem& p, Classe classe_posizione, bool in_trasportato,
                  const Visibilita& leggibili) {
    if ((d.richiede_personali && !leggibili.personali) || (d.richiede_particolari && !leggibili.particolari)) return false;
    // I dati personali dei passeggeri e delle case legati a un luogo sensibile si decifrano solo con tutti e due i permessi
    // (sezione dei legati): senza tutti e due un problema su un dato personale di un passeggero o di una casa puo' riguardarli.
    const auto legge = [&](Classe c) {
        if (c == Classe::Comune) return true;
        if (c == Classe::Personale) return leggibili.personali && (leggibili.particolari || !in_trasportato);
        return leggibili.particolari;
    };
    return legge(d.rivela_problema(p)) && legge(classe_posizione);
}

const DefinizioneControllo& definizione_controllo(Check c) {
    for (const auto& d : catalogo_controlli())
        if (d.controllo == c) return d;
    throw std::logic_error("controllo senza voce nel catalogo");
}

const char* nome_livello(Livello l) { return l == Livello::Errore ? "errore" : "avviso"; }

// --- Presentazione dei messaggi -----------------------------------------------------------------------

namespace {

const char* nome_elementi(kzero::Element e) {
    switch (e) {
        case kzero::Element::Company: return "le aziende";
        case kzero::Element::Place: return "i luoghi";
        case kzero::Element::Segment: return "i tratti di strada";
        case kzero::Element::Regulation: return "i regolamenti";
        case kzero::Element::Calendar: return "i calendari";
        case kzero::Element::School: return "le scuole e i centri";
        case kzero::Element::Client: return "i committenti";
        case kzero::Element::Contract: return "i contratti";
        case kzero::Element::Lot: return "i gruppi di servizi";
        case kzero::Element::Service: return "i servizi";
        case kzero::Element::Group: return "i gruppi di passeggeri";
        case kzero::Element::Passenger: return "i passeggeri";
        case kzero::Element::Trip: return "le corse";
        case kzero::Element::Vehicle: return "i mezzi";
        case kzero::Element::Depot: return "le rimesse";
        case kzero::Element::Transfer: return "i trasbordi";
        case kzero::Element::Holidays: return "i calendari delle festivita'";
        case kzero::Element::Norms: return "le norme";
        case kzero::Element::CompanySettings: return "le impostazioni delle aziende";
        case kzero::Element::Licence: return "le abilitazioni";
        case kzero::Element::VehicleUse: return "gli usi dei mezzi";
        case kzero::Element::ActivityType: return "i tipi di attivita'";
        case kzero::Element::AbsenceType: return "i tipi di assenza";
        case kzero::Element::StopType: return "i tipi di fermo";
        case kzero::Element::Competence: return "le competenze";
        case kzero::Element::Person: return "le persone";
        case kzero::Element::Shift: return "i turni";
        case kzero::Element::Rotation: return "le rotazioni";
        case kzero::Element::FixedAssignment: return "i servizi fissi";
        case kzero::Element::Block: return "i blocchi";
        case kzero::Element::Regime: return "i regimi sugli orari";
        case kzero::Element::WorkRule: return "le regole sugli orari";
        case kzero::Element::ReadingProfile: return "i profili di lettura degli elenchi utenti";
        case kzero::Element::ClientList: return "gli elenchi utenti dei committenti";
        case kzero::Element::ListUser: return "gli utenti degli elenchi";
        case kzero::Element::CardProfile: return "i profili delle schede dei servizi";
        case kzero::Element::ServiceCard: return "le schede dei servizi";
        case kzero::Element::CardTypeRule: return "le regole del tipo dei profili delle schede";
        case kzero::Element::Line: return "le linee";
        case kzero::Element::LineTrip: return "le corse di linea";
        case kzero::Element::LineLot: return "i lotti delle linee";
        case kzero::Element::Notice: return "i preavvisi";
        case kzero::Element::NoticeTrip: return "le corse di linea, le schede e le altre corse (una corsa di linea si indica con CL-..., una fatta da una scheda con il codice della scheda)";
    }
    return "gli elementi";
}

// Motivi di un avviso sugli orari (K-011, Param::Kind::Reasons): il testo e la classe di ognuno. Un motivo personale o
// particolare si vede solo con il suo parametro: senza, al suo posto "c'e' un motivo riservato".
struct Motivo {
    const char* codice;
    Classe classe;
    const char* testo;
};

const Motivo kMotivi[] = {
    {"assegnazione_del_giorno", Classe::Comune, "e' un'assegnazione del singolo giorno (la scelta dell'utente vince)"},
    {"categorie_presunte", Classe::Comune, "le categorie di tempo sono presunte (aziende.json versione 1)"},
    {"contratto_collettivo", Classe::Personale, "va confermato se la legge vale per il contratto collettivo della persona"},
    {"dati_incerti", Classe::Comune, "i dati non bastano a dirlo con certezza"},
    {"eccezione_soste_capolinea", Classe::Comune, "puo' valere l'eccezione delle soste ai capolinea (da confermare)"},
    {"estensione_come_regime", Classe::Comune,
     "va confermato se la legge vale per tutta la settimana, come il regime da cui prende le condizioni sulla corsa"},
    {"giornate_prima_del_pacchetto", Classe::Comune, "non si sa quando sono state fatte le giornate prima del pacchetto"},
    {"insieme_ad_altro_regime", Classe::Comune, "vale insieme a un altro regime e va confermato quale prevale"},
    {"lettura_prudente", Classe::Comune, "viola solo la lettura prudente della regola (da confermare)"},
    {"mezzo", Classe::Comune, "va confermato se la legge vale per le persone trasportabili del mezzo"},
    {"mezzo_non_noto", Classe::Comune, "il mezzo del turno non e' noto"},
    {"percorso_non_noto", Classe::Comune, "i km del percorso della corsa non sono noti"},
    {"preferenza", Classe::Comune, "e' una preferenza, non un limite rigido"},
    {"rapporto", Classe::Personale, "va confermato se la legge vale per il rapporto di lavoro della persona"},
    {"regime_da_confermare", Classe::Comune, "il regime e' da confermare nei dati"},
    {"regola_da_confermare", Classe::Comune, "la regola non ha una lettura certa (da confermare)"},
    {"ruolo", Classe::Comune, "va confermato se la legge vale per il ruolo nel turno"},
    {"forzatura_dell_azienda", Classe::Comune,
     "la corsa e' OUT per una forzatura dell'azienda: se la forzatura e' sbagliata, con i dati scritti vale la legge"},
    {"giornata_senza_corse", Classe::Comune, "in una giornata senza corse non si sa quale legge vale"},
    {"guida_esclusa", Classe::Comune,
     "conta come guida anche la guida delle corse che il regime esclude o forse esclude, che nella lettura certa conta come "
     "dicono i dati del regime (es. altre mansioni): va confermato"},
    {"servizi_occasionali", Classe::Particolare, "va confermato se la corsa e' un servizio occasionale"},
    {"straordinario_ricorrente", Classe::Comune, "va confermato cosa dice la legge dello straordinario in un turno ricorrente"},
    {"tipo_di_servizio", Classe::Particolare, "va confermato se la legge vale per il tipo di servizio della corsa"},
};

std::string testo_motivi(const std::string& codici, const Visibilita& v) {
    std::vector<std::string> testi;
    bool personale = false, particolare = false;
    std::size_t i = 0;
    while (i < codici.size()) {
        std::size_t j = codici.find(',', i);
        if (j == std::string::npos) j = codici.size();
        const std::string codice = codici.substr(i, j - i);
        i = j + 1;
        const Motivo* m = nullptr;
        for (const Motivo& x : kMotivi)
            if (codice == x.codice) m = &x;
        if (!m) throw std::logic_error("motivo senza testo nel catalogo: " + codice);
        if (!visibile(m->classe, v)) {
            (m->classe == Classe::Particolare ? particolare : personale) = true;
            continue;
        }
        testi.push_back(m->testo);
    }
    if (personale) testi.push_back("c'e' un motivo riservato (dati personali)");
    if (particolare) testi.push_back("c'e' un motivo riservato (dati particolari)");
    if (testi.empty()) return "";
    // ". E' un avviso perche' ...": il modello finisce con il punto, dopo {motivi}.
    std::string t = ". E' un avviso perche' ";
    for (std::size_t k = 0; k < testi.size(); ++k) t += (k ? "; " : "") + testi[k];
    return t;
}

std::string decimale(double x);

// I limiti di accesso non rispettati (K-044, Param::Kind::AccessLimits): "tipo:massima:valore del mezzo:cause" separati da ';', misure in
// millesimi e cause con il loro numero (limits_text in src/nucleo/limiti_luoghi.cpp). Qui le parole.
std::vector<std::string> spezza(const std::string& t, char separatore) {
    std::vector<std::string> v{""};
    for (const char c : t) {
        if (c == separatore) v.push_back("");
        else v.back() += c;
    }
    return v;
}
std::string testo_limiti(const std::string& codici) {
    static const char* const kCause[] = {"strada stretta", "curva o tornante stretto", "niente spazio per girarsi", "limite di peso",
                                         "altezza limitata", "strada sterrata o ripida", "strada dissestata, impraticabile o pericolosa", "altro"};
    struct Misura {
        const char *codice, *nome, *mezzo, *manca, *unita;
    };
    static const Misura kMisure[] = {{"lunghezza", "lunghezza massima", "il mezzo e' lungo", "la lunghezza del mezzo", "m"},
                                     {"larghezza", "larghezza massima", "il mezzo e' largo", "la larghezza del mezzo", "m"},
                                     {"altezza", "altezza massima", "il mezzo e' alto", "l'altezza del mezzo", "m"},
                                     {"massa", "massa massima", "il mezzo a pieno carico pesa", "la massa a pieno carico del mezzo", "t"}};
    std::string out;
    for (const std::string& limite : spezza(codici, ';')) {
        const std::vector<std::string> x = spezza(limite, ':');
        if (x.size() != 4) throw std::logic_error("limite di accesso scritto male nel nucleo: " + limite);
        std::string cause;
        if (!x[3].empty())
            for (const std::string& n : spezza(x[3], ',')) cause += (cause.empty() ? "" : "; ") + std::string(kCause[std::stoul(n)]);
        if (!cause.empty()) cause = " (" + cause + ")";
        const auto m = std::find_if(std::begin(kMisure), std::end(kMisure), [&](const Misura& y) { return x[0] == y.codice; });
        std::string t;
        if (m != std::end(kMisure)) {
            const auto valore = [&](const std::string& millesimi) { return decimale(std::stod(millesimi) / 1000.0) + " " + m->unita; };
            t = std::string(m->nome) + " " + valore(x[1]);
            if (x[2].empty()) t += cause + ", " + m->manca + " non e' scritta: non verificabile";
            else t += std::string(", ") + m->mezzo + " " + valore(x[2]) + cause;
        } else if (x[0] == "mezzo") {
            t = "divieto per questo mezzo" + cause;
        } else {
            // Le categorie scritte nel luogo; x[2] e' la categoria del mezzo quando il divieto vale perche' il mezzo e' piu' grande (M2 per un M3).
            const std::vector<std::string> categorie = spezza(x[1], '+');
            t = categorie.size() == 1 ? "divieto per la categoria " + x[1] : "divieto per le categorie " + categorie.front() + " e " + categorie.back();
            if (!x[2].empty()) t += ", che vale anche per i mezzi piu' grandi, " + x[2];
            t += cause;
        }
        out += (out.empty() ? "" : "; ") + t;
    }
    return out;
}

// 12.5 -> "12,5"; al massimo 3 decimali.
std::string decimale(double x) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o.setf(std::ios::fixed);
    o.precision(3);
    o << x;
    std::string s = o.str();
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    for (char& c : s)
        if (c == '.') c = ',';
    return s;
}

}  // namespace

std::vector<std::pair<kzero::Day, kzero::Day>> periodi_di_giorni(const std::vector<kzero::Day>& giorni) {
    std::vector<std::pair<kzero::Day, kzero::Day>> out;
    for (const kzero::Day d : giorni) {
        if (!out.empty() && d == out.back().second + 1) out.back().second = d;
        else if (out.empty() || d > out.back().second) out.push_back({d, d});
    }
    return out;
}

std::string testo_giorni(const std::vector<kzero::Day>& giorni) {
    const auto periodi = periodi_di_giorni(giorni);
    const auto data = [](kzero::Day d) { return kzero::text_from_day(d); };
    const auto uno = [&](const std::pair<kzero::Day, kzero::Day>& p) {
        return p.first == p.second ? data(p.first) : "dal " + data(p.first) + " al " + data(p.second);
    };
    if (periodi.empty()) return "";
    const std::size_t n = giorni.size();
    if (n == 1) return "il " + data(giorni.front());
    if (periodi.size() == 1) return "dal " + data(periodi[0].first) + " al " + data(periodi[0].second) + " (" + std::to_string(n) + " giorni)";
    constexpr std::size_t kMassimo = 6;   // oltre, si mostrano i primi periodi; l'elenco completo e' nel JSON
    std::string elenco;
    for (std::size_t i = 0; i < periodi.size() && i < kMassimo; ++i) elenco += (i ? ", " : "") + uno(periodi[i]);
    if (periodi.size() <= kMassimo) return "in " + std::to_string(n) + " giorni (" + elenco + ")";
    return "in " + std::to_string(n) + " giorni tra il " + data(giorni.front()) + " e il " + data(giorni.back()) + " (i primi: " +
           elenco + "...)";
}

// Giorni di inizio di settimane, mesi o periodi mobili: "nella settimana che comincia il 2026-11-09", "in 3 settimane che
// cominciano il 2026-11-09, il 2026-11-23 e il 2026-12-07".
std::string testo_inizi(const std::vector<kzero::Day>& giorni, const std::string& forma) {
    struct Forma {
        const char *nome, *uno, *molti;
    };
    static const Forma forme[] = {{"settimane", "nella settimana che comincia", "settimane che cominciano"},
                                  {"due_settimane", "nelle due settimane dalla settimana che comincia", "coppie di settimane che cominciano"},
                                  {"mesi", "nel mese che comincia", "mesi che cominciano"},
                                  {"periodi", "nel periodo che comincia", "periodi che cominciano"}};
    const Forma* f = nullptr;
    for (const Forma& x : forme)
        if (forma == x.nome) f = &x;
    if (!f) throw std::logic_error("forma dei giorni sconosciuta: " + forma);
    const auto data = [](kzero::Day d) { return kzero::text_from_day(d); };
    if (giorni.size() == 1) return std::string(f->uno) + " il " + data(giorni.front());
    // I periodi mobili cominciano in giorni consecutivi: si raggruppano come i giorni dei problemi.
    std::vector<std::string> pezzi;
    if (forma == "periodi") {
        for (const auto& [a, b] : periodi_di_giorni(giorni)) pezzi.push_back(a == b ? "il " + data(a) : "dal " + data(a) + " al " + data(b));
    } else {
        for (const kzero::Day d : giorni) pezzi.push_back("il " + data(d));
    }
    constexpr std::size_t kMassimo = 6;
    std::string elenco;
    for (std::size_t i = 0; i < pezzi.size() && i < kMassimo; ++i)
        elenco += (i == 0 ? "" : i + 1 == pezzi.size() ? " e " : ", ") + pezzi[i];
    if (pezzi.size() > kMassimo) elenco += "...";
    return "in " + std::to_string(giorni.size()) + " " + f->molti + " " + elenco;
}

struct Presentatore::Dati {
    const kzero::Package* pacchetto = nullptr;
    const std::map<std::string, int>* versioni = nullptr;
    Visibilita visibilita;
    std::optional<kzero::Index> indice;
    std::optional<LegameSensibile> legame;   // passeggeri e case legati a un luogo sensibile (riservatezza.hpp)
};

Presentatore::Presentatore(const kzero::Package* pacchetto, const std::map<std::string, int>* versioni, Visibilita visibilita)
    : dati_(std::make_unique<Dati>()) {
    dati_->pacchetto = pacchetto;
    dati_->versioni = versioni;
    dati_->visibilita = visibilita;
    if (pacchetto) {
        dati_->indice.emplace(*pacchetto);
        dati_->legame.emplace(&*dati_->indice);
    }
}

Presentatore::~Presentatore() = default;

std::string Presentatore::riferimento(kzero::Element e, const std::string& codice) const {
    if (!dati_->indice) return codice;
    const kzero::Index& idx = *dati_->indice;
    const kzero::Source* src = nullptr;
    std::string nome, campo = "nome";
    const auto da = [&](const auto* x) {
        if (x) {
            src = &x->src;
            nome = x->name;
        }
    };
    switch (e) {
        case kzero::Element::Company: da(idx.company(codice)); break;
        case kzero::Element::Place: da(idx.place(codice)); break;
        case kzero::Element::Segment: da(idx.segment(codice)); break;
        case kzero::Element::Calendar: da(idx.calendar(codice)); break;
        case kzero::Element::Holidays: da(idx.holidays(codice)); break;
        case kzero::Element::Norms: da(idx.norms(codice)); break;
        case kzero::Element::Person: da(idx.person(codice)); break;
        case kzero::Element::Shift: da(idx.shift(codice)); break;
        case kzero::Element::School: da(idx.school(codice)); break;
        case kzero::Element::Client: da(idx.client(codice)); break;
        case kzero::Element::Contract: da(idx.contract(codice)); break;
        case kzero::Element::Lot: da(idx.lot(codice)); break;
        case kzero::Element::Service: da(idx.service(codice)); break;
        case kzero::Element::Group: da(idx.group(codice)); break;
        case kzero::Element::Passenger: da(idx.passenger(codice)); break;
        case kzero::Element::Trip: da(idx.trip(codice)); break;
        case kzero::Element::Line: da(idx.package().line_register.line(codice)); break;
        case kzero::Element::LineTrip: da(idx.package().line_register.trip(codice)); break;
        case kzero::Element::LineLot: da(idx.package().line_register.lot(codice)); break;
        case kzero::Element::Regulation:
            if (const auto* r = idx.regulation(codice)) {
                src = &r->src;
                nome = r->title;
                campo = "titolo";
            }
            break;
        case kzero::Element::Vehicle:
            if (const auto* v = idx.vehicle(codice)) {
                src = &v->src;
                nome = v->plate;
                campo = "targa";
            }
            break;
        case kzero::Element::Depot:
        case kzero::Element::Transfer:
        case kzero::Element::CompanySettings:
        case kzero::Element::Licence:
        case kzero::Element::VehicleUse:
        case kzero::Element::ActivityType:
        case kzero::Element::AbsenceType:
        case kzero::Element::StopType:
        case kzero::Element::Competence:
        case kzero::Element::Rotation:
        case kzero::Element::FixedAssignment:
        case kzero::Element::Block:
        case kzero::Element::Regime:
        case kzero::Element::WorkRule:
        case kzero::Element::ReadingProfile:
        case kzero::Element::ClientList:
        case kzero::Element::CardProfile:
        case kzero::Element::ServiceCard:
        case kzero::Element::CardTypeRule:
        case kzero::Element::Notice:
        case kzero::Element::NoticeTrip:
        case kzero::Element::ListUser: break;   // K-019: solo il codice (il nome di un utente dell'elenco non serve nei messaggi)
    }
    if (!src || nome.empty() || !dati_->versioni) return codice;
    // La classe del nome viene dalla marcatura dello schema del file da cui viene l'elemento.
    const auto versione = dati_->versioni->find(src->file);
    const std::string schema = src->file.substr(0, src->file.rfind(".json"));
    if (versione == dati_->versioni->end()) return codice;
    const Classe classe = SchemiDati::incorporati().classe(schema, versione->second, src->pointer + "/" + campo);
    // Il nome di un passeggero, di una casa o di un committente privato (K-012) legati a un luogo sensibile vale come dato
    // particolare (riservatezza.hpp).
    const bool legato = classe == Classe::Personale && dati_->legame &&
                        ((e == kzero::Element::Passenger && dati_->legame->passeggero(codice)) ||
                         (e == kzero::Element::Place && dati_->legame->casa(codice)) ||
                         (e == kzero::Element::Client && dati_->legame->committente(codice)));
    const bool mostra = visibile(classe, dati_->visibilita) && (!legato || visibile(Classe::Particolare, dati_->visibilita));
    return mostra ? codice + " (" + nome + ")" : codice;
}

namespace {
// {numero:uno|altri} (K-022): il testo per 1 oppure per gli altri numeri, con "#" al posto del numero.
std::string numero_con_forma(const std::string& codice, long long n, const std::string& forma) {
    // K-028: {numero:=zero|uno|due...}: il testo scelto dal numero (0 il primo; un numero piu' grande prende l'ultimo), con "#" al posto
    // del numero. Le parole stanno nel catalogo; il nucleo da' solo il numero (es. il livello del limite, la strada scelta).
    if (!forma.empty() && forma.front() == '=') {
        std::vector<std::string> scelte{""};
        for (std::size_t i = 1; i < forma.size(); ++i) {
            if (forma[i] == '|') scelte.push_back("");
            else scelte.back() += forma[i];
        }
        if (n < 0) throw std::logic_error(codice + ": numero negativo per una scelta del testo");
        const std::string& scelta = scelte[std::min<std::size_t>(static_cast<std::size_t>(n), scelte.size() - 1)];
        std::string out;
        for (char c : scelta) out += c == '#' ? std::to_string(n) : std::string(1, c);
        return out;
    }
    const std::size_t barra = forma.find('|');
    if (barra == std::string::npos || forma.find('|', barra + 1) != std::string::npos)
        throw std::logic_error(codice + ": forma del numero senza \"uno|altri\"");
    const std::string scelta = n == 1 ? forma.substr(0, barra) : forma.substr(barra + 1);
    std::string out;
    for (char c : scelta) out += c == '#' ? std::to_string(n) : std::string(1, c);
    return out;
}
}  // namespace

std::string Presentatore::messaggio(const kzero::Problem& p) const {
    const DefinizioneControllo& d = definizione_controllo(p.check);
    if (p.variant < 0 || static_cast<std::size_t>(p.variant) >= d.messaggi.size())
        throw std::logic_error(d.codice + ": variante del messaggio inesistente");
    const auto personale = d.personali.find(p.variant);
    const bool nascosti = !d.personali_se_nascosti ||
                          std::any_of(p.params.begin(), p.params.end(),
                                      [](const kzero::Param& x) { return x.sensitivity == kzero::Param::Sensitivity::Personal; });
    const std::string& modello = personale != d.personali.end() && !visibile(Classe::Personale, dati_->visibilita) && nascosti
                                     ? personale->second
                                     : d.messaggi[static_cast<std::size_t>(p.variant)];
    std::string out;
    bool punto_da_valore = false;   // l'ultimo testo scritto e' un valore che finisce con il punto
    for (std::size_t i = 0; i < modello.size(); ++i) {
        if (modello[i] != '{') {
            // Un valore che finisce con il punto, seguito (anche dopo un valore vuoto) dal punto della frase: un punto solo.
            if (!(modello[i] == '.' && punto_da_valore)) out += modello[i];
            punto_da_valore = false;
            continue;
        }
        const std::size_t fine = modello.find('}', i);
        std::string nome = modello.substr(i + 1, fine - i - 1);
        // {giorni:settimane}: i giorni come inizi di settimane, mesi o periodi. K-022: {numero:uno|altri}, il testo per 1 o per gli
        // altri numeri (0 compreso), con "#" al posto del numero (es. {giornate:cambia # giornata|cambiano # giornate}).
        std::string forma;
        if (const std::size_t due_punti = nome.find(':'); due_punti != std::string::npos) {
            forma = nome.substr(due_punti + 1);
            nome = nome.substr(0, due_punti);
        }
        const auto it = std::find_if(p.params.begin(), p.params.end(), [&](const kzero::Param& x) { return x.name == nome; });
        if (it == p.params.end()) throw std::logic_error(d.codice + ": manca il valore {" + nome + "} del messaggio");
        const bool nascosto =
            (it->sensitivity == kzero::Param::Sensitivity::Personal && !visibile(Classe::Personale, dati_->visibilita)) ||
            (it->sensitivity == kzero::Param::Sensitivity::Particular && !visibile(Classe::Particolare, dati_->visibilita));
        std::string valore;
        if (nascosto) {
            valore = it->hidden.empty() ? std::string(kRiservato) : it->hidden;
        } else {
            switch (it->kind) {
                case kzero::Param::Kind::Text: valore = it->text; break;
                case kzero::Param::Kind::Number: valore = forma.empty() ? std::to_string(it->number) : numero_con_forma(d.codice, it->number, forma); break;
                case kzero::Param::Kind::Decimal: valore = decimale(it->decimal); break;
                case kzero::Param::Kind::Time: valore = kzero::text_from_minutes(static_cast<kzero::Minutes>(it->number)); break;
                case kzero::Param::Kind::Date: valore = kzero::text_from_day(static_cast<kzero::Day>(it->number)); break;
                case kzero::Param::Kind::Ref: valore = riferimento(it->element, it->text); break;
                case kzero::Param::Kind::Elements: valore = nome_elementi(it->element); break;
                case kzero::Param::Kind::Days: valore = forma.empty() ? testo_giorni(it->days) : testo_inizi(it->days, forma); break;
                case kzero::Param::Kind::Duration: valore = durata(it->number); break;
                case kzero::Param::Kind::Reasons: valore = testo_motivi(it->text, dati_->visibilita); break;
                case kzero::Param::Kind::AccessLimits: valore = testo_limiti(it->text); break;
            }
        }
        // Un valore che finisce con il punto, seguito dal punto della frase: un punto solo. Lo stesso per un valore che
        // comincia con il punto (i motivi, K-011) dopo un testo che finisce con il punto.
        if (!valore.empty() && valore.back() == '.' && fine + 1 < modello.size() && modello[fine + 1] == '.') valore.pop_back();
        if (!valore.empty() && valore.front() == '.' && !out.empty() && out.back() == '.') valore.erase(0, 1);
        out += valore;
        if (!valore.empty()) punto_da_valore = valore.back() == '.';
        i = fine;
    }
    return out;
}

}  // namespace kzero::api
