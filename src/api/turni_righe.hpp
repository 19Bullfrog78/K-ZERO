#pragma once
// K-Zero API - le righe "campo: valore" dei comandi dei turni (K-047): mezzo, luoghi, corse e attivita', le modifiche a pezzi, e come si applicano a una versione del turno.
// L'ordine degli elementi lo mette il programma (inizio, poi fine); chi scrive indica un elemento con il codice e l'ora, e se non basta il messaggio da' le scelte gia' pronte.

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain_models.hpp"

namespace kzero {
class Index;
}

namespace kzero::api::turni {

// Una riga scritta male (K-ERR-050): la riga (da 1) e perche'.
struct RigaSbagliata : std::runtime_error {
    RigaSbagliata(int r, const std::string& m) : std::runtime_error(m), riga(r) {}
    int riga;
};
// Una riga giusta che il turno non ammette (K-ERR-079).
struct RigaNonAmmessa : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Come si indica un elemento: il codice (della corsa, o del tipo di attivita') e, se serve, l'ora d'inizio e quello che lo distingue dagli altri.
struct Riferimento {
    kzero::Code codice;
    std::optional<kzero::Minutes> ora, fine;
    std::optional<kzero::Code> luogo, verso, calendario;   // calendario vuoto: "senza calendario"
    std::optional<kzero::Weekdays> giorni;                 // nessun giorno: "senza giorni"
    std::optional<std::vector<kzero::Code>> vale_con, non_vale_con;   // K-049; vale_con vuoto: "senza vale con"
    int numero = 0;                                        // "numero 2": il secondo di quelli uguali
};

struct Pezzo {
    enum class Cosa { Aggiungi, Togli, Sostituisci, Orario };
    Cosa cosa = Cosa::Aggiungi;
    Riferimento quale;          // Togli, Sostituisci, Orario
    kzero::ShiftItem nuovo;     // Aggiungi, Sostituisci
    kzero::Minutes dalle = 0, alle = 0;   // Orario
    int riga = 0;
};

// Quali righe legge il comando.
enum class Righe {
    Nuovo,        // nuovo-turno: il contenuto intero e il nome
    Cambia,       // cambia-turno: quello che cambia
    Versione,     // correggi-turno --versione: quello che cambia, e dal, al, giorni
    Turno,        // correggi-turno senza --versione: il nome
};

struct RigheDelTurno {
    std::optional<std::string> nome, nota;   // vuoti: "nessuno", "nessuna"
    std::optional<kzero::Code> calendario, inizio, fine;
    std::optional<kzero::ShiftVehicleMode> mezzo;
    kzero::Code codice_mezzo;                // con il mezzo preciso
    std::optional<std::vector<kzero::Code>> competenze;
    std::optional<std::optional<kzero::Day>> dal, al;        // il valore vuoto: "nessuno" (dall'inizio, senza fine)
    std::optional<std::optional<kzero::Weekdays>> giorni;    // il valore vuoto: "tutti"
    std::vector<kzero::ShiftItem> elementi;  // le righe "corsa" e "attivita": al posto di tutti quelli di prima
    std::vector<Pezzo> pezzi;
    bool azienda_o_ruolo = false;            // "azienda: ..." o "ruolo: ...": non si cambiano, il comando dice cosa fare
};

// "martedi", "martedi, giovedi" (--giorni e la riga "giorni").
kzero::Weekdays giorni_da(const std::string& testo);
std::string giorni_scritti(const kzero::Weekdays& w);   // "lunedi, mercoledi"

RigheDelTurno leggi_righe(const std::vector<std::string>& righe, Righe quali);

// L'ora d'inizio e quella di fine di un elemento (la corsa: quelle del suo pezzo). Vuote: la corsa non c'e', o il pezzo non si trova.
struct Orari {
    std::optional<kzero::Minutes> inizio, fine;
};
Orari orari_di(const kzero::ShiftItem& i, const kzero::Index& idx);

// Come si scrive per indicare l'elemento k, nel modo piu' corto che non e' ambiguo (es. "VUOTO 07:35", "C-LIN-549").
std::string come_si_indica(const std::vector<kzero::ShiftItem>& elementi, std::size_t k, const kzero::Index& idx);
// L'elemento in parole, per i messaggi: "la corsa C-LIN-549 (16:40)", "l'attivita' VUOTO delle 07:35".
std::string in_parole(const kzero::ShiftItem& i, const kzero::Index& idx);

// L'attivita' com'e', scritta come la si scrive sull'ingresso: "attivita: VUOTO / L-RIMESSA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1".
std::string riga_dell_attivita(const kzero::ShiftActivity& a);
// La corsa, o il suo pezzo, senza la nota: "corsa: C-LIN-549 / da F-PRADELLO / a F-VALFONDA-PIAZZA 17:04 / assistente azienda".
std::string riga_della_corsa(const kzero::ShiftTrip& c);

// Quale elemento dice la riga, tra quelli (K-049: le righe dei turni nei comandi delle linee); nessuno o piu' di uno: RigaNonAmmessa, con le scelte pronte.
std::size_t trova_uno(const std::vector<kzero::ShiftItem>& elementi, const Pezzo& p, const kzero::Index& idx);
bool ce_n_e(const std::vector<kzero::ShiftItem>& elementi, const Riferimento& r, const kzero::Index& idx);   // almeno uno
// I codici di un elemento nuovo ci sono; se no RigaNonAmmessa.
void ci_sono_i_codici(const kzero::ShiftItem& i, const kzero::Shift& s, const kzero::Index& idx);

// "da F-STAZIONE / a F-NUOVA 10:20": un pezzo di corsa senza il codice della corsa (K-049, le righe dei turni nei comandi delle linee).
kzero::ShiftTrip pezzo_di(const std::string& testo, int riga);

// Applica le righe alla versione v del turno s: i codici che non ci sono, un elemento ambiguo, una corsa tolta a cui serve ancora un'attivita' si rifiutano. cosa: quali campi
// cambiano davvero (i nomi dello schema, "correzioni[].cosa").
void applica(kzero::ShiftVersion& v, const RigheDelTurno& r, const kzero::Shift& s, const kzero::Index& idx, std::vector<std::string>& cosa);

}  // namespace kzero::api::turni
