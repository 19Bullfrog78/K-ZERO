// K-Zero - fuzzing (libFuzzer): l'elenco utenti del committente (K-019). Il bersaglio si sceglie con la variabile KZERO_BERSAGLIO:
// "elenco-archivio" (un file .xlsx intero), "elenco-foglio" (la parte XML di un foglio), "elenco-righe" (le righe del file); K-020 "elenco-campi" (i campi di una modifica a mano);
// K-021 "schede-righe" (le tre tabelle delle schede dei servizi); K-027 "punti-campi" (le righe dei punti degli utenti); K-028 "giri-campi" (le
// righe dei limiti dei posti e delle scelte sui giri); K-029 "ditta-campi" (le righe delle schede della ditta); K-031 "persone-righe" (il foglio
// delle schede persona) e "persone-campi" (le righe dei comandi a mano delle schede persona); K-045 "linee-campi" (le righe dei
// comandi delle linee); K-047 "turni-campi" (le righe dei comandi dei turni); K-048 "preavvisi-campi" (le righe dei preavvisi).
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "bersagli.hpp"

extern "C" int LLVMFuzzerTestOneInput(const unsigned char* dati, std::size_t n) {
    static const std::string bersaglio = [] {
        const char* b = std::getenv("KZERO_BERSAGLIO");
        return std::string(b ? b : "elenco-archivio");
    }();
    if (!kzero::fuzz::prova(bersaglio, dati, n)) {
        std::fprintf(stderr, "bersaglio sconosciuto: %s\n", bersaglio.c_str());
        std::abort();
    }
    return 0;
}
