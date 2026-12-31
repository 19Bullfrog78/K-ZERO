#pragma once
// K-Zero - bersagli del fuzzing (prove con dati casuali e deformati, docs/sicurezza.md). Ogni bersaglio riceve dei byte
// qualsiasi e li fa passare dal programma come farebbe un file o una riga di comando vera; un guasto (memoria,
// comportamento non definito, eccezione non prevista, risultato incoerente) ferma tutto. Gli stessi bersagli li usano:
// - i programmi di libFuzzer (fuzz_*.cpp, con -DKZERO_FUZZ=ON e clang), per cercare guasti nuovi;
// - il programma rigioca_fuzz, nelle prove normali, per ripetere ogni guasto gia' trovato (tests/fuzz/casi).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace kzero::fuzz {

// Il pacchetto demo con un file (es. "corse.json") sostituito dai byte da provare: lettura (codifica, JSON, schema,
// conversione), controlli sul contenuto, messaggi e posizioni con le classi dei dati.
void prova_file_del_pacchetto(const std::string& file, const std::uint8_t* dati, std::size_t n);

// Una riga di comando: gli argomenti sono separati dal byte 0 (un argomento vero non puo' contenerlo).
void prova_parametri(const std::uint8_t* dati, std::size_t n);

// Una data o un orario scritti come testo.
void prova_date_e_orari(const std::uint8_t* dati, std::size_t n);

// Cassaforte (K-010). Per non calcolare Argon2id a ogni caso questi bersagli usano una politica delle prove (1 passaggio,
// al massimo 64 KiB: tutto il resto e' rifiutato prima di calcolare), con una cassaforte preparata una volta sola dal
// demo (tre utenti, un cambio delle chiavi) e password di prova: il programma kzero non ha questa politica.
// - il file della cassaforte, aperto da ognuno dei tre utenti;
void prova_cassaforte(const std::uint8_t* dati, std::size_t n);
// - il testo decifrato di una sezione (le voci), unito ai file normali del demo;
void prova_cassaforte_voci(const std::uint8_t* dati, std::size_t n);
// - il file del registro degli accessi, con la cassaforte aperta;
void prova_registro(const std::uint8_t* dati, std::size_t n);
// - il testo decifrato del registro (voci e catena);
void prova_registro_voci(const std::uint8_t* dati, std::size_t n);
// - una password scritta (forma e regole delle password nuove).
void prova_password(const std::uint8_t* dati, std::size_t n);
// I semi dei bersagli della cassaforte, come file nella cartella <cartella>/<bersaglio>/ (preparati a ogni giro: la
// cassaforte ha chiavi casuali).
void scrivi_semi_cassaforte(const std::string& cartella);
// Ogni seme della cassaforte nel suo bersaglio (prove normali, rigioca_fuzz --semi).
int prova_semi_cassaforte();

// Elenco utenti del committente (K-019), con i limiti del programma:
// - un file .xlsx intero (archivio, parti, XML, foglio);
void prova_elenco_archivio(const std::uint8_t* dati, std::size_t n);
// - la parte XML di un foglio (e la stessa come tabella dei testi condivisi);
void prova_elenco_foglio(const std::uint8_t* dati, std::size_t n);
// - le righe del file: testo con le colonne separate da tabulazioni (prima riga i titoli), lette con i due profili di prova
//   del pacchetto demo con tests/esempi/k019-elenco (orari, percorsi, stato), poi il confronto con l'elenco;
void prova_elenco_righe(const std::uint8_t* dati, std::size_t n);
// K-020: i campi di una modifica a mano scritti sull'ingresso (limiti, poi letti con i profili di prova), e la modifica applicata a
// un elenco (aggiunta e cambio): mai un'eccezione, mai un valore fuori dai limiti, mai un codice ripetuto.
void prova_elenco_campi(const std::uint8_t* dati, std::size_t n);
// I semi dell'elenco (file .xlsx e XML costruiti dai testi di tests/esempi/k019-elenco), in <cartella>/<bersaglio>/.
void scrivi_semi_elenco(const std::string& cartella);
int prova_semi_elenco();
// K-021: le schede dei servizi lette dai fogli (testo con le colonne separate da tabulazioni, i fogli separati da una riga "@@") con
// i profili di prova: mai una scheda accettata con i totali che non tornano, mai la data scelta dal programma, mai documenti non conformi
// agli schemi o diversi dalla scheda. K-023: il quarto foglio (interruzioni) e i due profili alla versione 2 di tests/esempi/k023-schede:
// mai un'interruzione rovesciata, fuori dal periodo, sovrapposta o su una data elencata accettata, mai una scuola senza la sua riga fuori
// dalla coincidenza, mai una versione senza giorni scritta, mai una sospensione fuori dal periodo del calendario.
void prova_schede_righe(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_schede(const std::string& cartella);
int prova_semi_schede();
// K-027: le righe dei punti scritte sull'ingresso (assegna-punto, le righe pronte di conferma-punti, non-frequenta, il "chi" dello sblocco a
// voce): mai un'eccezione, mai un valore fuori dai limiti o di un altro comando accettato, la stessa lettura due volte; poi la voce letta
// scritta in una storia di prova: mai un giorno prima della sua data cambiato, mai una voce tolta, la voce nuova vale dalla sua data.
void prova_punti_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_punti(const std::string& cartella);
// Anche i semi dei file del K-027 (elenco alla versione 3 in tests/fuzz/semi, lo stradario di tests/esempi/k027-punti) nei loro bersagli.
int prova_semi_punti();

// K-028: le righe di kzero limite-posti e scelta-giro scritte sull'ingresso: mai un'eccezione, mai un valore fuori dai limiti o di un altro
// comando accettato (i posti da 1 a 999, la strada tra le tre, il mezzo solo con il mezzo piu' grande), la stessa lettura due volte.
void prova_giri_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_giri(const std::string& cartella);
// Anche il seme di giri.json (tests/fuzz/semi) nel suo bersaglio.
int prova_semi_giri();

// K-029: le righe delle schede della ditta scritte sull'ingresso (nuova-, cambia-, stato-scheda-ditta, quale-vale): mai un'eccezione, la stessa
// lettura due volte, mai valori di un altro comando accettati; poi, da zero sul demo: mai una scheda che non torna scritta, mai una scheda
// cambiata se rifiutata.
void prova_ditta_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_ditta(const std::string& cartella);
// Anche il seme di schede_ditta.json (tests/fuzz/semi) nel suo bersaglio.
int prova_semi_ditta();

// K-031: le schede persona. "persone-righe": il foglio (dopo le caselle unite: testo con le colonne separate da tabulazioni, "#" un numero,
// "?1"/"?0" una casella vero/falso, "!" una cella che non si legge) letto con il profilo di prova a due righe dei titoli: mai una riga che non
// torna accettata (la casa da un lato solo e il verso da li', i giorni con l'ora di riferimento, chi fa come la regola del profilo), la stessa
// lettura due volte, e lo stesso file riletto nel pacchetto mai una scheda o una versione nuova. "persone-campi": le righe di tutti i comandi
// a mano, mai un'eccezione, la stessa lettura due volte, mai valori di un altro comando; una scheda a mano scritta torna sempre. Dal K-033
// anche le righe della casa, della correzione dell'indirizzo e del punto: mai la casa, l'indirizzo, i giorni o "consegna:" fuori dal loro
// comando, mai un campo vuoto (togliere) fuori dalla correzione, le coordinate sempre nei limiti.
void prova_persone_righe(const std::uint8_t* dati, std::size_t n);
void prova_persone_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_persone(const std::string& cartella);
// Anche i semi di profili_schede_persona.json e schede_persona.json (tests/fuzz/semi) nei loro bersagli.
int prova_semi_persone();

// K-045: le righe dei comandi delle linee (nuova-linea, nuova-corsa-linea, cambia-, correggi-corsa-linea, correggi-linea, lotto-linee): mai
// un'eccezione, la stessa lettura due volte, mai valori di un altro comando accettati; poi, da zero e su ogni versione del registro del seme: una
// versione accettata torna, rispetta lo schema e si rilegge uguale, una rifiutata non cambia.
void prova_linee_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_linee(const std::string& cartella);
// Anche il seme di linee.json (tests/fuzz/semi) nel suo bersaglio.
int prova_semi_linee();

// K-047: le righe dei comandi dei turni scritte sull'ingresso (turni-campi): lette due volte allo stesso modo, applicate a ogni turno del demo; un turno accettato e' in ordine di
// orario, rispetta lo schema e si rilegge uguale; uno rifiutato non cambia. Ogni elemento si indica in un modo che lo trova.
void prova_turni_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_turni(const std::string& cartella);
int prova_semi_turni();

// K-048: le righe dei comandi dei preavvisi (preavvisi-campi): mai un'eccezione che non sia K-ERR-050; un preavviso accettato rispetta lo schema e si rilegge uguale. Con i semi di
// preavvisi.json, linee.json alla versione 3 e aziende.json alla versione 8 nei loro bersagli.
void prova_preavvisi_campi(const std::uint8_t* dati, std::size_t n);
void scrivi_semi_preavvisi(const std::string& cartella);
int prova_semi_preavvisi();

// I file del formato, cioe' i bersagli "pacchetto-<file>".
std::vector<std::string> file_del_formato();

// Esegue il bersaglio con quel nome ("pacchetto-corse.json", "parametri", "date-e-orari", "cassaforte",
// "cassaforte-voci", "registro", "registro-voci", "password", "elenco-archivio", "elenco-foglio", "elenco-righe", "elenco-campi", "schede-righe",
// "punti-campi", "giri-campi", "ditta-campi", "persone-righe", "persone-campi", "linee-campi", "turni-campi", "preavvisi-campi"); false se non esiste.
bool prova(const std::string& bersaglio, const std::uint8_t* dati, std::size_t n);

}  // namespace kzero::fuzz
