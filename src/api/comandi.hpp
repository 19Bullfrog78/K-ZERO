#pragma once
// K-Zero API - definizione unica dei comandi e dei loro parametri.
// Da questa tabella nascono la lettura della riga di comando, la descrizione del programma
// (kzero descrivi) e l'esecuzione: nulla va riscritto a mano una seconda volta.

#include <optional>
#include <string>
#include <vector>

#include "uscita.hpp"

namespace kzero::api {

inline constexpr const char* kNomeProgramma = "kzero";
inline constexpr const char* kUso = "kzero <comando> [argomenti] [parametri]";
// Frase finale dei messaggi di errore sui parametri: indica dove trovare l'elenco completo.
inline constexpr const char* kVediDescrivi = " Elenco completo di comandi e parametri: kzero descrivi.";

// Parametri letti e controllati, pronti per il comando.
struct Parametri {
    Formato formato = Formato::Testo;
    bool includi_dati_personali = false;
    bool includi_dati_particolari = false;
    std::optional<kzero::Day> data;       // --data (kzero giornata, kzero ore)
    std::optional<kzero::Day> dal, al;    // --dal e --al (kzero ore, K-011)
    std::string persona;                  // --persona: vuoto = non scritto
    std::string mezzo;                    // --mezzo: vuoto = non scritto
    // Cassaforte (K-010)
    std::string utente;                   // --utente: chi apre la cassaforte; vuoto = non scritto
    bool password_da_ingresso = false;    // --password-da-ingresso: le password dall'ingresso standard, una per riga
    std::string scrivi;                   // --scrivi: la cartella che il comando scrive o cambia; vuoto = non scritto
    std::optional<kzero::Day> conservazione;   // --conservazione: fino a quando si tengono i dati
    std::string nuovo_utente;             // --nuovo-utente
    std::string permessi;                 // --permessi: personali, particolari, tutti
    std::string utente_da_togliere;       // --utente-da-togliere
    std::string per_utente;               // --per-utente: password nuova per un altro utente
    // Elenco utenti del committente (K-019)
    std::string profilo;                  // --profilo: profilo di lettura (profili_elenchi.json)
    int anno_scolastico = 0;              // --anno-scolastico AAAA-AAAA: il primo anno (0 = non scritto)
    std::string elenco;                   // --elenco: completo o parziale
    std::string utente_elenco;            // --utente-elenco: codice dell'utente dell'elenco (kzero sblocco)
    std::string tratta;                   // --tratta: sigla della tratta del profilo (kzero sblocco)
    std::string riferimento;              // --riferimento: riferimento dello sblocco (es. la mail del committente)
    std::optional<kzero::Day> data_sblocco;   // --data dello sblocco, scritta dall'utente
    bool togli = false;                   // --togli: toglie lo sblocco
    // Schede dei servizi (K-021)
    std::string contratto;                // --contratto: il contratto dei servizi fatti dalle schede
    std::string validita;                 // --validita: attivazione, presa-in-carico o una data (per tutto il file)
    std::string validita_schede;          // --validita-scheda: "NR=valore" per una o piu' schede (separate da ";")
    std::string scheda;                   // --scheda: codice o ID della scheda (kzero togli-scheda)
    bool tutte = false;                   // --tutte: toglie tutte le versioni della scheda
    // Punti degli utenti dell'elenco (K-027)
    std::optional<kzero::Day> fino_al;    // --fino-al: chiude uno sblocco o un periodo "non frequenta" (l'ultimo giorno)
    bool a_voce = false;                  // --a-voce: sblocco detto a voce (chi l'ha detto dall'ingresso standard)
    std::string giorni;                   // --giorni: i giorni della settimana di uno sblocco (es. "mercoledi" o "lunedi,mercoledi")
    bool tutti = false;                   // --tutti: proponi-punti anche per chi ha gia' un punto
    // Posti liberi per giro (K-028)
    std::string servizio;                 // --servizio: il numero del servizio del committente (il Nr prima della barra)
    std::string committente;              // --committente: il committente del servizio
    int giro = 0;                         // --giro: il numero del giro (da 1); 0 = non scritto, -1 = scritto male
    // Schede della ditta (K-029)
    std::string copia;                    // --copia: la scheda da copiare (codice o ID)
    int versione = 0;                     // --versione: il numero della versione (da 1); 0 = non scritto, -1 = scritto male
    std::string stato;                    // --stato: mandata, accettata, respinta, ritirata
    std::string confronta;                // --confronta: la scheda da confrontare (codice o ID)
    int versione_confronto = 0;           // --versione-confronto: la versione della scheda da confrontare
    // Schede persona (K-031)
    std::string stessa_persona;           // --stessa-persona: "Numero=Numero" o "Numero=PT-000001" (separate da ";")
    std::string come;                     // --come: la persona che resta (kzero stessa-persona)
    std::string luogo;                    // --luogo: il luogo da sospendere (kzero sospendi-schede-persona)
    bool no = false;                      // --no: persone diverse (kzero stessa-persona)
    // Casa e punto della persona (K-033)
    std::string casa;                     // --casa: la casa (luogo privato porta a porta) da correggere (kzero indirizzo-casa)
    std::string punto;                    // --punto: il punto fuori casa (PU-000001) da completare, togliere o accorciare
    // Visto sull'ora (K-037)
    std::string giorno;                   // --giorno: il giorno della settimana del visto (lunedi ... domenica)
    // Linee (K-045)
    std::string corsa;                    // --corsa: la corsa di linea (CL-000001)
    std::string linea;                    // --linea: la linea affidata (LN-000001)
    std::string linee;                    // --linee: una o piu' linee, separate da ";"
    std::string lotto;                    // --lotto: il lotto
    std::string decisa_da;                // --decisa-da: chi ha deciso la fine (committente, azienda) o l'interruzione (anche causa_esterna)
    // I cambi temporanei delle linee (K-046)
    int deviazione = 0;                   // --deviazione: il numero (da 1); 0 = non scritto, -1 = scritto male
    std::string corse;                    // --corse: una o piu' corse di linea, separate da ";"
    std::string date;                     // --date: uno o piu' giorni, separati da ";"
    bool righe_dei_turni = false;         // --righe: il comando legge dall'ingresso le righe dei turni (K-049)
    bool riapri = false;                  // --riapri: toglie la fine a una deviazione o a un'interruzione
    // Turni (K-047)
    std::string turno;                    // --turno: il codice del turno
    std::string azienda;                  // --azienda: l'azienda del turno nuovo, o quella dell'elenco
    std::string ruolo;                    // --ruolo: autista, assistente, secondo-autista
    std::string numeri;                   // --numero e --numeri (K-048): il numero di un preavviso, o piu' d'uno separati da ";"
    bool accetta_errori = false;          // --accetta-errori: scrive anche con un errore tra turni, che un altro comando chiudera'
    std::vector<std::string> argomenti;   // argomenti del comando (es. la cartella), nell'ordine della definizione
};

// Argomento obbligatorio scritto senza nome, dopo il comando (es. kzero controlla <cartella>).
struct DefinizioneArgomento {
    std::string nome;          // "cartella"
    std::string descrizione;
};

enum class TipoParametro {
    Interruttore,   // senza valore: presente o assente (es. --includi-dati-personali)
    Scelta,         // un valore fra quelli ammessi (es. --formato json)
    Valore,         // un valore libero di una certa forma (es. --data 2026-10-15, --persona P-A)
};

// Forma di un valore libero; la controlla la lettura dei parametri, prima del comando.
enum class FormaValore {
    Data,      // AAAA-MM-GG, un giorno che esiste nel calendario
    Codice,    // codice K-Zero: lettere senza accenti, cifre, '-', '_' e '.'; al massimo 64 caratteri
    Percorso,  // una cartella: testo non vuoto, al massimo 4096 byte, senza a capo (K-010, --scrivi)
    Testo,     // K-019: una riga di testo (UTF-8, da 1 a 300 byte, senza caratteri di controllo), es. --riferimento
    AnnoScolastico,   // K-019: AAAA-AAAA, due anni di fila (es. 2026-2027)
};

struct DefinizioneParametro {
    std::string nome;                   // con i due trattini: "--formato"
    TipoParametro tipo = TipoParametro::Interruttore;
    std::vector<std::string> valori;    // Scelta: valori ammessi, in ordine alfabetico
    std::string predefinito;            // Scelta: valore usato se il parametro manca
    FormaValore forma = FormaValore::Codice;   // Valore: forma del valore
    bool obbligatorio = false;                 // Valore e Scelta: va sempre scritto
    std::vector<std::string> incompatibili;    // parametri che non si possono scrivere insieme a questo
    std::string descrizione;
    // Mette il valore nei Parametri ("" per un interruttore presente).
    void (*applica)(Parametri&, const std::string& valore) = nullptr;
};

// Nome e valore del parametro --formato, comune a tutti i comandi.
inline constexpr const char* kParametroFormato = "--formato";
inline constexpr const char* kFormatoJson = "json";

// Risultato di un comando: l'uscita completa (testo o JSON) e il codice di uscita
// (0 riuscito; 1 se il comando ha trovato errori nei dati, es. kzero controlla).
struct Risultato {
    std::string uscita;
    int codice = 0;
};

struct DefinizioneComando;
// Esegue il comando e restituisce il risultato.
using Esecutore = Risultato (*)(const DefinizioneComando&, const Parametri&);

struct DefinizioneComando {
    std::string nome;
    std::string descrizione;
    std::vector<DefinizioneArgomento> argomenti;   // obbligatori, nell'ordine in cui si scrivono
    std::vector<DefinizioneParametro> parametri;   // in ordine alfabetico, --formato compreso
    Schema schema;                                 // schema della sua uscita JSON
    Esecutore esegui = nullptr;
};

// Tutti i comandi, in ordine alfabetico.
const std::vector<DefinizioneComando>& comandi();

// Comando con quel nome, oppure nullptr.
const DefinizioneComando* trova_comando(const std::string& nome);

// Nomi dei comandi separati da virgola: "controlla, descrivi, dimostrazione, versione".
std::string nomi_comandi();

// Come si scrive il comando: "kzero controlla <cartella> [parametri]".
std::string forma_comando(const DefinizioneComando& c);

// Tutti gli schemi delle uscite JSON prodotte oggi (comandi ed errore), in ordine alfabetico.
std::vector<Schema> schemi();

// Schemi di uscite non piu' prodotte, tenuti per controllare i documenti salvati prima.
const std::vector<Schema>& schemi_ritirati();

}  // namespace kzero::api
