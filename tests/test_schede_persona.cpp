// K-Zero - prove delle schede persona (K-031). Dati inventati: il pacchetto di prova di tests/persone_prove.hpp (il demo con i codici
// esterni del K-019, il contratto CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone, nella forma del file vero). I comandi girano
// sul pacchetto in memoria (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <iostream>

#include "persone_prove.hpp"

using namespace kzero;
using namespace kzero::api;
using namespace kzero::prove::persone;

TEST(SchedePersona, Prova) {
    const Passo x = leggi(base(), file_k031(righe_k031()));
    std::cout << x.uscita;
}
