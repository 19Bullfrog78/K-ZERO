#pragma once
// K-Zero API - (K-043) una regola sola per i problemi nelle uscite: quali si mostrano, quali si contano soltanto e quali non sono
// verificati. E' la regola di kzero controlla (K-010, K-012): un problema che l'utente non puo' calcolare con le classi che apre (i permessi)
// non si mostra e non si conta, e il suo controllo va nella riga "non verificato"; un problema che rivela un dato particolare (salute), per
// quello che dice o per il dato in cui sta la sua posizione, senza --includi-dati-particolari si conta soltanto; gli altri si mostrano.
// La usano kzero controlla (e giornata, ore, dimostrazione, che passano da controlla_lettura), posti-liberi, limite-posti, scelta-giro e le
// scritture delle schede della ditta. Ogni nuova uscita con dei problemi passa da qui.

#include <cstddef>
#include <iterator>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "lettore.hpp"
#include "schemi_dati.hpp"
#include "uscita.hpp"

namespace kzero::api {

// I controlli non verificati per una classe che l'utente non puo' aprire (in ordine di codice).
struct NonVerificati {
    Classe classe = Classe::Personale;
    std::vector<std::string> controlli;
};

struct ProblemiMostrati {
    std::vector<std::size_t> mostrati;   // gli indici dei problemi da mostrare, nell'ordine in cui sono arrivati
    int errori = 0, avvisi = 0;          // tutti i problemi verificati, anche quelli contati soltanto
    int errori_del_piano = 0;            // errori del piano (K-011), compresi in errori (anche se contati soltanto)
    int errori_riservati = 0, avvisi_riservati = 0;   // rivelano un dato particolare: senza l'opzione si contano soltanto
    // Fissa per comando, mai ricavata dai problemi trovati (direbbe che c'e' un dato particolare): i controlli che il comando puo' dare e che
    // richiedono una classe che l'utente non apre. Senza nessuno, la classe non c'e'.
    std::vector<NonVerificati> non_verificati;
};

// I problemi di un comando con i controlli che il comando puo' dare (dichiarati accanto alle funzioni che li producono). La dichiarazione
// serve solo alla riga "non verificato": un problema di un controllo non dichiarato si filtra con le stesse regole del catalogo, e il comando
// non si ferma.
ProblemiMostrati problemi_mostrati(const std::vector<kzero::Problem>& problemi, const std::vector<kzero::Check>& controlli_del_comando,
                                   const Lettura& lettura, const Visibilita& visibilita);

// Tutti i controlli del catalogo (kzero controlla).
std::vector<kzero::Check> tutti_i_controlli();

// I controlli di un comando dagli elenchi dichiarati accanto alle funzioni che li producono (es. kSeatsReportChecks in posti.hpp).
template <std::size_t... N>
std::vector<kzero::Check> controlli_di(const kzero::Check (&... elenchi)[N]) {
    std::vector<kzero::Check> v;
    (v.insert(v.end(), std::begin(elenchi), std::end(elenchi)), ...);
    return v;
}

// "1 errore e 2 avvisi", "nessun errore e 1 avviso".
std::string errori_e_avvisi(int errori, int avvisi);
// "particolari", "personali".
const char* nome_classe(Classe c);

// Le righe di testo, uguali a quelle di kzero controlla: i problemi contati soltanto (vuota se nessuno) e una riga per classe non
// verificata (con_riepilogo: "ne' tra i problemi ne' nel riepilogo", come in kzero controlla).
std::string riga_problemi_riservati(int errori_riservati, int avvisi_riservati);
std::string righe_non_verificati(const std::vector<NonVerificati>& non_verificati, bool con_riepilogo);
// I campi JSON, con la forma di kzero controlla: "problemi_riservati" {errori, avvisi} e "non_verificato" [{servono, controlli}].
Json problemi_riservati_json(int errori_riservati, int avvisi_riservati);
Json non_verificato_json(const std::vector<NonVerificati>& non_verificati);

}  // namespace kzero::api
