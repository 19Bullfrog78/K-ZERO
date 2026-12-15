// K-Zero API - una regola sola per i problemi nelle uscite (vedi problemi_mostrati.hpp).
#include "problemi_mostrati.hpp"

#include <set>

#include "controlli_catalogo.hpp"
#include "riservatezza.hpp"

namespace kzero::api {

ProblemiMostrati problemi_mostrati(const std::vector<kzero::Problem>& problemi, const std::vector<kzero::Check>& controlli_del_comando,
                                   const Lettura& lettura, const Visibilita& visibilita) {
    ProblemiMostrati f;
    const Visibilita& leggibili = lettura.leggibili;
    for (std::size_t i = 0; i < problemi.size(); ++i) {
        const kzero::Problem& p = problemi[i];
        const DefinizioneControllo& d = definizione_controllo(p.check);
        const Classe posizione = classe_della_posizione(p.where, lettura);
        // Cassaforte (K-010): un problema che l'utente non puo' calcolare con le classi che apre non si mostra e non si conta (sarebbe fatto
        // su dati mancanti): la riga "non verificato" dice quali controlli.
        if (!verificabile(d, p, posizione, in_trasportato(p.where, lettura), leggibili)) continue;
        (d.livello == Livello::Errore ? f.errori : f.avvisi) += 1;
        if (d.livello == Livello::Errore && d.piano) f.errori_del_piano += 1;
        // Il problema rivela il piu' riservato tra cio' che dice in se' e il dato in cui sta la sua posizione. Se e' un dato particolare
        // (salute), di base si conta soltanto: niente codice, messaggio, posizione.
        if (piu_riservata(d.rivela_problema(p), posizione) == Classe::Particolare && !visibile(Classe::Particolare, visibilita)) {
            (d.livello == Livello::Errore ? f.errori_riservati : f.avvisi_riservati) += 1;
            continue;
        }
        f.mostrati.push_back(i);
    }
    const std::set<kzero::Check> dichiarati(controlli_del_comando.begin(), controlli_del_comando.end());
    for (const Classe c : {Classe::Personale, Classe::Particolare}) {
        if (c == Classe::Personale ? leggibili.personali : leggibili.particolari) continue;
        NonVerificati nv;
        nv.classe = c;
        for (const DefinizioneControllo& d : catalogo_controlli())   // in ordine di codice
            if (dichiarati.count(d.controllo) && (c == Classe::Personale ? d.richiede_personali : d.richiede_particolari))
                nv.controlli.push_back(d.codice);
        if (!nv.controlli.empty()) f.non_verificati.push_back(std::move(nv));
    }
    return f;
}

std::vector<kzero::Check> tutti_i_controlli() {
    std::vector<kzero::Check> v;
    for (const DefinizioneControllo& d : catalogo_controlli()) v.push_back(d.controllo);
    return v;
}

std::string errori_e_avvisi(int errori, int avvisi) {
    const auto n = [](int x, const char* uno, const char* molti) {
        return x == 0 ? std::string("nessun ") + uno : std::to_string(x) + " " + (x == 1 ? uno : molti);
    };
    return n(errori, "errore", "errori") + " e " + n(avvisi, "avviso", "avvisi");
}

const char* nome_classe(Classe c) { return c == Classe::Particolare ? "particolari" : "personali"; }

std::string riga_problemi_riservati(int errori_riservati, int avvisi_riservati) {
    if (errori_riservati + avvisi_riservati == 0) return "";
    return "Problemi sui dati particolari (salute), non elencati uno per uno: " + errori_e_avvisi(errori_riservati, avvisi_riservati) +
           ". Per vederli: --includi-dati-particolari.\n";
}

std::string righe_non_verificati(const std::vector<NonVerificati>& non_verificati, bool con_riepilogo) {
    std::string t;
    for (const NonVerificati& nv : non_verificati) {
        std::string codici;
        for (const std::string& x : nv.controlli) codici += (codici.empty() ? "" : ", ") + x;
        t += std::string("Non verificato (servono i dati ") + nome_classe(nv.classe) + ", che l'utente non puo' aprire): i " +
             "controlli sui dati " + nome_classe(nv.classe) + " stessi e quelli che li usano (" + codici + "). I loro risultati non sono " +
             (con_riepilogo ? "ne' tra i problemi ne' nel riepilogo.\n" : "tra i problemi.\n");
    }
    return t;
}

Json problemi_riservati_json(int errori_riservati, int avvisi_riservati) {
    return {{"errori", errori_riservati}, {"avvisi", avvisi_riservati}};
}

Json non_verificato_json(const std::vector<NonVerificati>& non_verificati) {
    Json nv = Json::array();
    for (const NonVerificati& x : non_verificati) nv.push_back({{"servono", nome_classe(x.classe)}, {"controlli", x.controlli}});
    return nv;
}

}  // namespace kzero::api
