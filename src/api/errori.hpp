#pragma once
// K-Zero API - errori: codice fisso K-ERR-nnn, messaggio in italiano, posizione quando esiste.
// Elenco completo e spiegato in docs/errori.md: una prova controlla che coincida con questo catalogo.

#include <exception>
#include <optional>
#include <string>
#include <vector>

#include "uscita.hpp"

namespace kzero::api {

// Codici di uscita del programma.
enum class CodiceUscita : int {
    Riuscito = 0,
    ErroreDati = 1,
    ErroreParametri = 2,
    ErroreInterno = 3,
};

struct SignificatoUscita {
    CodiceUscita codice;
    std::string significato;
};

// Significato di ogni codice di uscita, in ordine di codice.
const std::vector<SignificatoUscita>& codici_uscita();

// Errori che il programma sa segnalare. Il codice K-ERR di ognuno sta nel catalogo.
enum class Errore {
    MancaComando,
    ComandoSconosciuto,
    ParametroSconosciuto,
    ArgomentoNonPrevisto,
    ValoreMancante,
    ValoreNonAmmesso,
    ParametroRipetuto,
    ParametroSenzaValore,
    ErroreInterno,
    UscitaNonScrivibile,
    MancaArgomento,
    CartellaNonTrovata,
    ParametroObbligatorio,
    ValoreScrittoMale,
    ParametriIncompatibili,
    DataFuoriPeriodo,
    ElementoNonTrovato,
    PacchettoConErrori,
    // Cassaforte (K-010)
    PasswordNonDisponibile,
    PasswordNonAmmessa,
    UtenteSconosciuto,
    PasswordSbagliata,
    PermessoMancante,
    CassaforteIlleggibile,
    CassaforteVersioneSconosciuta,
    CassaforteDiUnAltroPacchetto,
    ParametriCassaforteNonAmmessi,
    CassaforteManomessa,
    RegistroIlleggibile,
    ScritturaNonRiuscita,
    PacchettoSenzaCassaforte,
    ServeUtente,
    CartellaGiaPresente,
    ManifestoDaAggiornare,
    ChiusuraNonVerificata,
    UtentiNonAmmessi,
    PacchettoDiverso,
    CassaforteMancante,
    // Orari di lavoro (K-011)
    PeriodoRovesciato,
    PeriodoIncompleto,
    // Elenco utenti del committente (K-019)
    FileDaLeggereIlleggibile,
    FileExcelNonValido,
    FormatoXls,
    ColonnaMancante,
    ProfiloNonTrovato,
    ScriviDiversa,
    ElencoSoloNumeri,
    UtenteElencoNonTrovato,
    SbloccoNonAmmesso,
    CampiScrittiMale,      // K-020: i campi di una modifica a mano (ingresso standard)
    ModificaNonAmmessa,    // K-020: una modifica a mano che non si puo' fare
    ContrattoNonValido,    // K-021: --contratto che non c'e' o di un altro committente
    ValiditaScrittaMale,   // K-021: --validita o --validita-scheda scritti male
    SchedaNonTrovata,      // K-021: --scheda che non c'e' nel registro
    ToglimentoNonAmmesso,  // K-021: kzero togli-scheda non si puo' fare
    SchedaDellaSceltaNonNelFile,   // K-025: --validita-scheda nomina un Nr che non e' nel foglio delle schede
    PuntoNonAmmesso,       // K-027: un punto di un utente che non si puo' scrivere (kzero assegna-punto, conferma-punti)
    NonFrequentaNonAmmesso,  // K-027: un periodo "non frequenta" che non si puo' scrivere (kzero non-frequenta)
    LimitePostiNonAmmesso,   // K-028: un limite dei posti che non si puo' scrivere (kzero limite-posti)
    SceltaGiroNonAmmessa,    // K-028: una scelta per un giro che non si puo' scrivere (kzero scelta-giro)
    SchedaDittaNonAmmessa,   // K-029: una scheda della ditta che non si puo' scrivere o cambiare (kzero nuova-scheda-ditta, cambia-...)
    StatoSchedaNonAmmesso,   // K-029: un passaggio di stato non ammesso (kzero stato-scheda-ditta)
    LegameNonAmmesso,        // K-029: un legame o una scelta non ammessi (kzero lega-scheda-ditta, quale-vale)
    SchedaPersonaNonTrovata,       // K-031: la scheda persona o la persona del comando non c'e'
    SchedaPersonaNonAmmessa,       // K-031: una scheda persona che non si puo' scrivere, cambiare o togliere
    PersonaNonAmmessa,             // K-031: stessa persona, persone diverse, nome, --stessa-persona non ammessi
    SceltaViaggioNonAmmessa,       // K-031: scelta sull'orario o su chi fa il viaggio non ammessa
    SospensioneNonAmmessa,         // K-031: sospensione delle schede persona non ammessa
    ConsegnaNonAmmessa,            // K-031: eccezione alla consegna non ammessa (mai senza documento)
    DerogaNonAmmessa,              // K-032: deroga alla finestra oraria non ammessa (kzero deroga-persona)
    OrarioFuoriFinestra,           // K-032: orario della ditta fuori dalla finestra (kzero orario-persona)
    CasaNonAmmessa,                // K-033: casa o indirizzo non ammessi (kzero casa-persona, indirizzo-casa, indirizzo-visto)
    PuntoPersonaNonAmmesso,        // K-033: punto fuori casa non ammesso (kzero punto-persona)
    LegamePersonaNonAmmesso,       // K-034: legame persona -> scheda servizio non ammesso (kzero lega-persona, conferma-legami)
    VistoOraNonAmmesso,            // K-037: visto sull'ora non ammesso (kzero orario-visto)
    LineaNonAmmessa,               // K-045: una scrittura delle linee non ammessa (il messaggio dice perche')
    LineaNonTrovata,               // K-045: la linea, la corsa, la versione o il lotto del comando non c'e'
    TurnoNonAmmesso,               // K-047: una scrittura dei turni non ammessa (il messaggio dice perche')
    TurnoNonTrovato,               // K-047: il turno o la sua versione non c'e'
    PreavvisoNonAmmesso,           // K-048: un preavviso non ammesso (il messaggio dice perche')
    PreavvisoNonTrovato,           // K-048: il numero del preavviso non c'e'
    TurniChiedonoUnaScelta,        // K-049: una corsa di linea cambia, e i turni che la seguono chiedono una riga in piu' nello stesso comando
    ErroriNuoviNelPacchetto,       // K-045: "correggi" o "togli" darebbero al pacchetto un errore nuovo nei dati
};

struct DefinizioneErrore {
    Errore errore;
    std::string codice;          // "K-ERR-001": fisso, mai riusato per altro
    CodiceUscita uscita;
    std::string descrizione;     // breve; identica in docs/errori.md
};

// Catalogo completo, in ordine di codice.
const std::vector<DefinizioneErrore>& catalogo_errori();
const DefinizioneErrore& definizione_errore(Errore e);

// Schema JSON dei documenti di errore.
const Schema& schema_errore();

// Dove sta il problema, quando lo si sa (es. una cella di un file di dati).
struct Posizione {
    std::string file;
    int riga = 0;      // 0 = non nota
    int colonna = 0;   // 0 = non nota
};

// Errore da mostrare all'utente: codice dal catalogo, messaggio del caso preciso, posizione.
class ErroreKZero : public std::exception {
public:
    ErroreKZero(Errore errore, std::string messaggio, std::optional<Posizione> posizione = std::nullopt);

    const DefinizioneErrore& definizione() const { return *definizione_; }
    const std::string& messaggio() const { return messaggio_; }
    const std::optional<Posizione>& posizione() const { return posizione_; }
    const char* what() const noexcept override { return messaggio_.c_str(); }

private:
    const DefinizioneErrore* definizione_;
    std::string messaggio_;
    std::optional<Posizione> posizione_;
};

// Codice di uscita per un elenco di errori: quello del piu' grave (3 interno, 2 parametri, 1 dati).
int codice_uscita(const std::vector<ErroreKZero>& errori);

// Testo per l'uscita di errore, nel formato richiesto (una riga per errore, oppure un documento JSON).
std::string testo_errori(const std::vector<ErroreKZero>& errori, Formato formato);

}  // namespace kzero::api
