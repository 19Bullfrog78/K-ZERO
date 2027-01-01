// K-Zero API - tabella dei comandi: l'unico posto dove si dichiarano comandi e parametri.
#include "comandi.hpp"

#include <algorithm>
#include <tuple>

#include "errori.hpp"
#include "esecutori.hpp"
#include "tempo.hpp"

namespace kzero::api {

namespace {

DefinizioneParametro parametro_formato() {
    DefinizioneParametro p;
    p.nome = kParametroFormato;
    p.tipo = TipoParametro::Scelta;
    p.valori = {kFormatoJson, "testo"};
    p.predefinito = "testo";
    p.descrizione = "Formato dell'uscita: testo per le persone, json per i programmi e gli assistenti AI.";
    p.applica = [](Parametri& par, const std::string& valore) {
        par.formato = valore == kFormatoJson ? Formato::Json : Formato::Testo;
    };
    return p;
}

DefinizioneParametro parametro_dati_personali() {
    DefinizioneParametro p;
    p.nome = "--includi-dati-personali";
    p.tipo = TipoParametro::Interruttore;
    p.descrizione = "Mostra i dati personali (nomi, indirizzi, case, punti porta a porta, motivi scritti a mano), "
                    "che di base sono sostituiti dal codice dell'elemento. Vale per il testo e per il JSON.";
    p.applica = [](Parametri& par, const std::string&) { par.includi_dati_personali = true; };
    return p;
}

DefinizioneParametro parametro_dati_particolari() {
    DefinizioneParametro p;
    p.nome = "--includi-dati-particolari";
    p.tipo = TipoParametro::Interruttore;
    p.descrizione = "Mostra i dati particolari sulla salute (carrozzine, assistente necessario, servizio per disabili), "
                    "che di base sono nascosti (\"riservato\"). Vale per il testo e per il JSON.";
    p.applica = [](Parametri& par, const std::string&) { par.includi_dati_particolari = true; };
    return p;
}

DefinizioneParametro parametro_data() {
    DefinizioneParametro p;
    p.nome = "--data";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Data;
    p.obbligatorio = true;
    p.descrizione = "Il giorno da mostrare, dentro il periodo del pacchetto (il programma non usa l'orologio).";
    p.applica = [](Parametri& par, const std::string& valore) { par.data = kzero::day_from_text(valore); };
    return p;
}

// Orari di lavoro (K-011): un giorno (--data) oppure un periodo (--dal e --al), dentro il periodo del pacchetto.
DefinizioneParametro parametro_data_o_periodo() {
    DefinizioneParametro p = parametro_data();
    p.obbligatorio = false;
    p.incompatibili = {"--dal", "--al"};
    p.descrizione = "Il giorno da mostrare, dentro il periodo del pacchetto; oppure un periodo con --dal e --al (il programma non "
                    "usa l'orologio).";
    return p;
}

DefinizioneParametro parametro_periodo(bool inizio) {
    DefinizioneParametro p;
    p.nome = inizio ? "--dal" : "--al";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Data;
    p.incompatibili = {"--data"};
    p.descrizione = inizio ? "Primo giorno del periodo da mostrare (con --al), dentro il periodo del pacchetto."
                           : "Ultimo giorno del periodo da mostrare (con --dal, incluso), dentro il periodo del pacchetto.";
    if (inizio) p.applica = [](Parametri& par, const std::string& valore) { par.dal = kzero::day_from_text(valore); };
    else p.applica = [](Parametri& par, const std::string& valore) { par.al = kzero::day_from_text(valore); };
    return p;
}

DefinizioneParametro parametro_persona_ore() {
    DefinizioneParametro p;
    p.nome = "--persona";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Codice;
    p.descrizione = "Solo gli orari di questa persona (codice di persone.json).";
    p.applica = [](Parametri& par, const std::string& valore) { par.persona = valore; };
    return p;
}

DefinizioneParametro parametro_persona() {
    DefinizioneParametro p;
    p.nome = "--persona";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Codice;
    p.incompatibili = {"--mezzo"};
    p.descrizione = "Solo la giornata di questa persona (codice di persone.json): i turni che fa e quelli che non puo' fare.";
    p.applica = [](Parametri& par, const std::string& valore) { par.persona = valore; };
    return p;
}

DefinizioneParametro parametro_mezzo() {
    DefinizioneParametro p;
    p.nome = "--mezzo";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Codice;
    p.incompatibili = {"--persona"};
    p.descrizione = "Solo la giornata di questo mezzo (codice di mezzi.json): i turni che lo usano e quelli che non puo' fare.";
    p.applica = [](Parametri& par, const std::string& valore) { par.mezzo = valore; };
    return p;
}

// --- Cassaforte (K-010) ---------------------------------------------------------------------------------------------

DefinizioneParametro parametro_utente(bool obbligatorio) {
    DefinizioneParametro p;
    p.nome = "--utente";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Codice;
    p.obbligatorio = obbligatorio;
    p.descrizione = obbligatorio ? "Chi apre la cassaforte (codice dell'utente); la password si chiede dopo, mai come parametro."
                                 : "Chi apre la cassaforte, se il pacchetto ne ha una (codice dell'utente); la password si chiede "
                                   "dopo, mai come parametro. I dati e i parametri --includi-dati-* valgono entro i suoi permessi.";
    p.applica = [](Parametri& par, const std::string& valore) { par.utente = valore; };
    return p;
}

DefinizioneParametro parametro_password_da_ingresso() {
    DefinizioneParametro p;
    p.nome = "--password-da-ingresso";
    p.tipo = TipoParametro::Interruttore;
    p.descrizione = "Le password dall'ingresso standard, una per riga, nell'ordine in cui il comando le chiede (per le prove e "
                    "per un'interfaccia); senza, si chiedono al terminale senza eco. Mai come parametro ne' in una variabile "
                    "d'ambiente.";
    p.applica = [](Parametri& par, const std::string&) { par.password_da_ingresso = true; };
    return p;
}

DefinizioneParametro parametro_scrivi(const std::string& descrizione) {
    DefinizioneParametro p;
    p.nome = "--scrivi";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Percorso;
    p.obbligatorio = true;
    p.descrizione = descrizione;
    p.applica = [](Parametri& par, const std::string& valore) { par.scrivi = valore; };
    return p;
}

DefinizioneParametro parametro_conservazione() {
    DefinizioneParametro p;
    p.nome = "--conservazione";
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Data;
    p.obbligatorio = true;
    p.descrizione = "Fino a quando si tengono i dati personali e particolari (GDPR art. 5 c. 1 lett. e): passata la data, ogni "
                    "apertura lo ricorda.";
    p.applica = [](Parametri& par, const std::string& valore) { par.conservazione = kzero::day_from_text(valore); };
    return p;
}

DefinizioneParametro parametro_codice(const char* nome, std::string descrizione, bool obbligatorio,
                                      void (*applica)(Parametri&, const std::string&)) {
    DefinizioneParametro p;
    p.nome = nome;
    p.tipo = TipoParametro::Valore;
    p.forma = FormaValore::Codice;
    p.obbligatorio = obbligatorio;
    p.descrizione = std::move(descrizione);
    p.applica = applica;
    return p;
}

DefinizioneParametro parametro_permessi() {
    DefinizioneParametro p;
    p.nome = "--permessi";
    p.tipo = TipoParametro::Scelta;
    p.valori = {"particolari", "personali", "tutti"};
    p.obbligatorio = true;   // una scelta sui permessi si scrive sempre: nessun valore predefinito
    p.descrizione = "I permessi del nuovo utente: i dati personali, quelli particolari (salute) o tutti e due; al massimo quelli "
                    "di chi lo aggiunge.";
    p.applica = [](Parametri& par, const std::string& valore) { par.permessi = valore; };
    return p;
}

const char* kCartellaPacchetto = "Cartella del pacchetto dati, con il manifesto pacchetto.json.";

std::vector<DefinizioneComando> comandi_cassaforte() {
    const Schema cassaforte{"cassaforte", 1};
    const auto base = [] { return std::vector<DefinizioneParametro>{parametro_formato(), parametro_password_da_ingresso()}; };
    std::vector<DefinizioneComando> c;
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella nuova in cui scrivere il pacchetto chiuso (non deve esserci gia')."));
        p.push_back(parametro_utente(true));
        p.push_back(parametro_conservazione());
        c.push_back({"chiudi",
                     "Chiude un pacchetto in chiaro nella cassaforte: scrive in una cartella nuova i file normali senza i dati "
                     "personali e particolari, la cassaforte cifrata con quei dati e il registro degli accessi. Chi chiude "
                     "diventa il primo utente (con i permessi dei dati personali e particolari) e sceglie la password, chiesta "
                     "due volte. Prima di dire fatto riapre il pacchetto e controlla che i dati siano identici. L'originale non "
                     "si tocca: va cancellato a mano.",
                     {{"cartella", "Cartella del pacchetto in chiaro da chiudere (manifesto versione 2)."}},
                     p, cassaforte, esegui_chiudi});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso da aggiornare (stessa cassaforte, stessi utenti, stesso "
                                     "registro)."));
        p.push_back(parametro_utente(true));
        c.push_back({"richiudi",
                     "Rimette nella cassaforte di un pacchetto chiuso i dati corretti di un'uscita in chiaro (kzero esporta): "
                     "sostituisce i file normali e i dati della cassaforte, tiene utenti e registro. Serve chi ha i dati personali "
                     "e particolari. Riapre e controlla prima di dire fatto.",
                     {{"cartella", "Cartella del pacchetto in chiaro con i dati corretti."}},
                     p, cassaforte, esegui_richiudi});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella nuova in cui scrivere l'uscita in chiaro (non deve esserci gia')."));
        p.push_back(parametro_utente(true));
        c.push_back({"esporta",
                     "Uscita in chiaro di un pacchetto chiuso, per correggere i dati: scrive in una cartella nuova il pacchetto "
                     "con i dati che l'utente puo' aprire, in chiaro. Scritta nel registro. La cartella in chiaro va cancellata "
                     "appena richiuso il pacchetto (kzero richiudi).",
                     {{"cartella", kCartellaPacchetto}}, p, cassaforte, esegui_esporta});
    }
    {
        auto p = base();
        p.push_back(parametro_utente(true));
        c.push_back({"cassaforte",
                     "Mostra la cassaforte di un pacchetto: codice, chiusura, data di conservazione, quanti valori personali e "
                     "particolari, utenti con i loro permessi, voci del registro. Mai i dati.",
                     {{"cartella", kCartellaPacchetto}}, p, cassaforte, esegui_cassaforte});
    }
    {
        auto p = base();
        p.push_back(parametro_utente(true));
        c.push_back({"registro",
                     "Mostra il registro degli accessi alla cassaforte, dopo averne controllato la catena: per ogni voce data e "
                     "ora (UTC), utente, comando, classi aperte e mostrate. Mai i dati. La lettura stessa e' una voce.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"registro", 1}, esegui_registro});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso a cui aggiungere l'utente."));
        p.push_back(parametro_utente(true));
        p.push_back(parametro_codice("--nuovo-utente", "Il codice del nuovo utente.", true,
                                     [](Parametri& par, const std::string& v) { par.nuovo_utente = v; }));
        p.push_back(parametro_permessi());
        c.push_back({"aggiungi-utente",
                     "Aggiunge un utente alla cassaforte, con al massimo i permessi di chi lo aggiunge. Si chiedono la password "
                     "di chi aggiunge e quella nuova del nuovo utente (due volte al terminale): l'ha scritta chi aggiunge, e il "
                     "nuovo utente la cambia al primo uso (avviso K-CTR-100).",
                     {}, p, cassaforte, esegui_aggiungi_utente});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso da cui togliere l'utente."));
        p.push_back(parametro_utente(true));
        p.push_back(parametro_codice("--utente-da-togliere", "Il codice dell'utente da togliere.", true,
                                     [](Parametri& par, const std::string& v) { par.utente_da_togliere = v; }));
        c.push_back({"togli-utente",
                     "Toglie un utente dalla cassaforte: chi lo toglie deve avere i dati personali e particolari. Le chiavi dei "
                     "dati che aveva si rifanno e i dati si ricifrano, anche quelli di chi va in un luogo sensibile (si aprono "
                     "solo con tutti e due i permessi): l'utente tolto non apre la versione nuova. Non si toglie l'ultimo utente "
                     "ne' l'ultimo che legge i dati personali o particolari. Dopo, le password vanno cambiate (avvisi K-CTR-099 e, "
                     "a ogni apertura di chi ha ricevuto le chiavi nuove in una busta, K-CTR-098).",
                     {}, p, cassaforte, esegui_togli_utente});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso."));
        p.push_back(parametro_utente(true));
        p.push_back(parametro_codice("--per-utente",
                                     "Password nuova per un altro utente (persa la sua): serve avere tutti i suoi permessi. "
                                     "Senza, si cambia la propria.",
                                     false, [](Parametri& par, const std::string& v) { par.per_utente = v; }));
        c.push_back({"password",
                     "Cambia la propria password, oppure ne da' una nuova a un altro utente che l'ha persa (con --per-utente): "
                     "non c'e' recupero ne' chiave di ripristino. Si chiedono la password di chi la cambia e quella nuova (due "
                     "volte al terminale). In tutti e due i casi l'utente riceve anche una coppia di chiavi nuova; una password "
                     "data a un altro va cambiata al primo uso (avviso K-CTR-100).",
                     {}, p, cassaforte, esegui_password});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso."));
        p.push_back(parametro_utente(true));
        p.push_back(parametro_conservazione());
        c.push_back({"conservazione",
                     "Cambia la data di conservazione dei dati della cassaforte. Serve chi ha i dati personali e particolari.",
                     {}, p, cassaforte, esegui_conservazione});
    }
    {
        auto p = base();
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso di cui cancellare la cassaforte."));
        p.push_back(parametro_utente(true));
        c.push_back({"cancella",
                     "Cancella la cassaforte e il suo registro: prima si distruggono le chiavi (le fessure degli utenti), poi i "
                     "file. Stampa un resoconto da conservare (data, utente, quanti valori per classe, mai i dati). Serve chi ha "
                     "i dati personali e particolari. Le copie vecchie del file restano cifrate dove sono.",
                     {}, p, cassaforte, esegui_cancella});
    }
    return c;
}

// --- Elenco utenti del committente (K-019) ---------------------------------------------------------------------------

std::vector<DefinizioneComando> comandi_elenco() {
    std::vector<DefinizioneComando> c;
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa del secondo argomento: con --scrivi le "
                                                  "novita' si scrivono nella cassaforte; senza, si vedono soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        p.push_back(parametro_codice("--profilo", "Il profilo di lettura del file (codice di profili_elenchi.json).", true,
                                     [](Parametri& par, const std::string& v) { par.profilo = v; }));
        DefinizioneParametro a;
        a.nome = "--anno-scolastico";
        a.tipo = TipoParametro::Valore;
        a.forma = FormaValore::AnnoScolastico;
        a.obbligatorio = true;
        a.descrizione = "L'anno scolastico del file (es. 2026-2027): le date senza anno dal mese d'inizio del profilo a dicembre "
                        "sono del primo anno, le altre del secondo.";
        a.applica = [](Parametri& par, const std::string& v) { par.anno_scolastico = std::stoi(v.substr(0, 4)); };
        p.push_back(a);
        DefinizioneParametro e;
        e.nome = "--elenco";
        e.tipo = TipoParametro::Scelta;
        e.valori = {"completo", "parziale"};
        e.obbligatorio = true;   // nessun valore predefinito: un elenco completo fa uscire chi non c'e'
        e.descrizione = "completo = il file ha tutti gli utenti del committente: chi non c'e' esce (solo se tutte le righe si "
                        "leggono); parziale = solo alcuni (es. una zona): nessuno esce.";
        e.applica = [](Parametri& par, const std::string& v) { par.elenco = v; };
        p.push_back(e);
        c.push_back({"leggi-elenco",
                     "Legge l'elenco utenti che il committente manda in un file Excel (.xlsx), con il profilo di lettura dei dati, "
                     "e lo confronta con quello gia' nel pacchetto chiuso: nuovi, cambiati (quali campi), invariati, usciti, righe "
                     "illeggibili e avvisi. Senza --scrivi mostra soltanto cosa cambierebbe (scrive solo la voce del registro); "
                     "con --scrivi mette le novita' nella cassaforte, dopo aver riaperto in memoria il pacchetto nuovo. Serve chi "
                     "ha i dati personali e particolari. Del file si tiene solo l'impronta.",
                     {{"file", "Il file Excel (.xlsx) del committente, che non si modifica mai."},
                      {"cartella", "Cartella del pacchetto chiuso (livello completo)."}},
                     p, Schema{"elenco", 2}, esegui_leggi_elenco});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true)};
        p.push_back(parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento."));
        p.push_back(parametro_codice("--utente-elenco", "Il codice dell'utente dell'elenco (es. U-000012).", true,
                                     [](Parametri& par, const std::string& v) { par.utente_elenco = v; }));
        p.push_back(parametro_codice("--tratta", "La sigla della tratta del profilo (es. RP).", true,
                                     [](Parametri& par, const std::string& v) { par.tratta = v; }));
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.incompatibili = {"--togli", "--fino-al"};
        r.descrizione = "Il riferimento dello sblocco (es. la mail del committente, o \"a voce\" con chi e quando), obbligatorio per "
                        "aggiungerlo. Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        DefinizioneParametro d;
        d.nome = "--data";
        d.tipo = TipoParametro::Valore;
        d.forma = FormaValore::Data;
        d.incompatibili = {"--togli", "--fino-al"};
        d.descrizione = "La data dello sblocco, scritta dall'utente (il programma non usa l'orologio), obbligatoria per aggiungerlo.";
        d.applica = [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); };
        p.push_back(d);
        DefinizioneParametro g;
        g.nome = "--togli";
        g.tipo = TipoParametro::Interruttore;
        g.incompatibili = {"--data", "--riferimento", "--giorni", "--al", "--a-voce", "--fino-al"};
        g.descrizione = "Toglie uno sblocco della tratta scritto per errore (con piu' sblocchi della tratta, --dal dice quale).";
        g.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        p.push_back(g);
        // K-027: per giorni e per periodo, a voce, la chiusura da un giorno.
        DefinizioneParametro gi;
        gi.nome = "--giorni";
        gi.tipo = TipoParametro::Valore;
        gi.forma = FormaValore::Testo;
        gi.incompatibili = {"--togli", "--fino-al"};
        gi.descrizione = "Solo in questi giorni della settimana (es. \"mercoledi\" o \"lunedi,mercoledi\"); senza, tutti i giorni.";
        gi.applica = [](Parametri& par, const std::string& v) { par.giorni = v; };
        p.push_back(gi);
        DefinizioneParametro da;
        da.nome = "--dal";
        da.tipo = TipoParametro::Valore;
        da.forma = FormaValore::Data;
        da.incompatibili = {"--fino-al"};
        da.descrizione = "Primo giorno in cui vale lo sblocco (senza: da sempre); con --togli, quale sblocco togliere.";
        da.applica = [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); };
        p.push_back(da);
        DefinizioneParametro al;
        al.nome = "--al";
        al.tipo = TipoParametro::Valore;
        al.forma = FormaValore::Data;
        al.incompatibili = {"--togli", "--fino-al"};
        al.descrizione = "Ultimo giorno in cui vale lo sblocco (senza: senza fine).";
        al.applica = [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); };
        p.push_back(al);
        DefinizioneParametro av;
        av.nome = "--a-voce";
        av.tipo = TipoParametro::Interruttore;
        av.incompatibili = {"--togli", "--fino-al"};
        av.descrizione = "Lo sblocco e' stato detto a voce dal committente: chi l'ha detto si scrive sull'ingresso standard (\"chi: ...\", dato "
                         "personale), dopo la password; --riferimento e --data restano obbligatori.";
        av.applica = [](Parametri& par, const std::string&) { par.a_voce = true; };
        p.push_back(av);
        DefinizioneParametro fa;
        fa.nome = "--fino-al";
        fa.tipo = TipoParametro::Valore;
        fa.forma = FormaValore::Data;
        fa.incompatibili = {"--togli", "--giorni", "--dal", "--al", "--a-voce", "--data", "--riferimento"};
        fa.descrizione = "Chiude lo sblocco della tratta che vale quel giorno: e' l'ultimo giorno in cui vale (i giorni prima non cambiano).";
        fa.applica = [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); };
        p.push_back(fa);
        c.push_back({"sblocco",
                     "Aggiunge (con --riferimento e --data) o toglie (con --togli) lo sblocco di una tratta di un utente "
                     "dell'elenco del committente: un utente sospeso viaggia su quella tratta. Lo scrive l'utente di K-Zero (nel file "
                     "del committente non c'e'); una lettura dell'elenco non lo cancella mai. Dal K-027 anche per giorni della settimana "
                     "(--giorni) e per periodo (--dal, --al), a voce (--a-voce), e si chiude da un giorno (--fino-al); piu' sblocchi della "
                     "stessa tratta non hanno giorni in comune. Stessa scrittura e stessi permessi di kzero leggi-elenco (dati personali e "
                     "particolari), voce nel registro.",
                     {{"cartella", "Cartella del pacchetto chiuso."}}, p, Schema{"sblocco", 2}, esegui_sblocco});
    }
    // K-020: modifiche a mano dell'elenco. Stessi parametri di base; i valori dei campi dall'ingresso standard, mai come parametri.
    const auto base_a_mano = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi la modifica si "
                                                  "scrive nella cassaforte; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento della modifica " + di_che + " (es. la mail del committente). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        DefinizioneParametro d;
        d.nome = "--data";
        d.tipo = TipoParametro::Valore;
        d.forma = FormaValore::Data;
        d.obbligatorio = true;
        d.descrizione = "La data della modifica, scritta dall'utente (il programma non usa l'orologio): non prima dell'ultima modifica a "
                        "mano dello stesso campo (lo stesso giorno va bene).";
        d.applica = [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); };
        p.push_back(d);
        return p;
    };
    const auto utente_elenco = [] {
        return parametro_codice("--utente-elenco", "Il codice dell'utente dell'elenco (es. U-000012).", true,
                                [](Parametri& par, const std::string& v) { par.utente_elenco = v; });
    };
    const std::string campi_da_ingresso =
        " I campi si scrivono sull'ingresso standard (mai come parametri: finirebbero nella storia dei comandi e nell'elenco dei processi), "
        "una riga per campo, \"campo: valore\", fino alla fine o a una riga vuota (con --password-da-ingresso la password e' la prima "
        "riga): nome, scuola, stato, percorsi, fermata, comune, frazione, via, civico, classe, sezione e \"orari <titolo della "
        "colonna>\", con le notazioni del file del committente lette con il profilo dell'elenco. Serve chi ha i dati personali e "
        "particolari; senza --scrivi mostra soltanto cosa cambierebbe.";
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto chiuso (livello completo)."}};
    {
        auto p = base_a_mano("(aggiunta)");
        p.push_back(parametro_codice("--profilo", "Il profilo di lettura dell'elenco del committente (codice di profili_elenchi.json).", true,
                                     [](Parametri& par, const std::string& v) { par.profilo = v; }));
        DefinizioneParametro a;
        a.nome = "--anno-scolastico";
        a.tipo = TipoParametro::Valore;
        a.forma = FormaValore::AnnoScolastico;
        a.descrizione = "Solo se il committente non ha ancora un elenco nel pacchetto: il suo anno scolastico (es. 2026-2027).";
        a.applica = [](Parametri& par, const std::string& v) { par.anno_scolastico = std::stoi(v.substr(0, 4)); };
        p.push_back(a);
        c.push_back({"aggiungi-in-elenco",
                     "Aggiunge a mano un utente all'elenco del committente (es. una mail con un utente nuovo), con un codice nuovo (mai dal "
                     "nome, unico in tutto il pacchetto). Servono nome, scuola e stato. Resta \"aggiunto a mano\" finche' un file del "
                     "committente lo porta; una lettura completa senza di lui non lo toglie." + campi_da_ingresso,
                     cartella, p, Schema{"modifica_elenco", 1}, esegui_aggiungi_in_elenco});
    }
    {
        auto p = base_a_mano("(cambio)");
        p.push_back(utente_elenco());
        c.push_back({"cambia-in-elenco",
                     "Cambia a mano uno o piu' campi di un utente dell'elenco (es. una mail con un cambio di casa, di orari, di stato, di "
                     "ditta). Un campo si sostituisce intero (la casa con tutte le sue parti, gli orari una colonna alla volta); i campi "
                     "non scritti restano come sono. Si ricorda il valore di prima: alla lettura del file vince l'informazione piu' nuova, "
                     "e quando non si puo' sapere resta il valore a mano." + campi_da_ingresso,
                     cartella, p, Schema{"modifica_elenco", 1}, esegui_cambia_in_elenco});
    }
    {
        auto p = base_a_mano("(utente tolto)");
        p.push_back(utente_elenco());
        c.push_back({"togli-da-elenco",
                     "Toglie a mano un utente dall'elenco (es. una mail: lascia il servizio): esce subito dal piano e se ne va davvero, con i "
                     "suoi sblocchi, alla prima lettura completa del file senza di lui. Si annulla con kzero rimetti-in-elenco. Serve chi ha i "
                     "dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"modifica_elenco", 1}, esegui_togli_da_elenco});
    }
    {
        auto p = base_a_mano("(utente rimesso)");
        p.push_back(utente_elenco());
        c.push_back({"rimetti-in-elenco",
                     "Annulla il togliere a mano di un utente; oppure rimette nell'elenco un utente fuori elenco (uscito, tenuto per uno "
                     "sblocco: es. una mail dice che torna), che resta finche' un file del committente lo riporta. Serve chi ha i dati "
                     "personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"modifica_elenco", 1}, esegui_rimetti_in_elenco});
    }
    {
        auto p = base_a_mano("(utente cancellato)");
        p.push_back(utente_elenco());
        c.push_back({"cancella-da-elenco",
                     "Cancella subito un utente da tutto il pacchetto, con i suoi sblocchi: non resta niente di lui e il suo codice non si "
                     "da' mai a nessun altro. Se il file del committente lo ha ancora, la lettura dopo lo aggiunge come utente nuovo. Serve "
                     "chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"modifica_elenco", 1}, esegui_cancella_da_elenco});
    }
    return c;
}

// --- Schede dei servizi (K-021) ---------------------------------------------------------------------------------------

std::vector<DefinizioneComando> comandi_schede() {
    std::vector<DefinizioneComando> c;
    const auto testo = [](const char* nome, bool obbligatorio, std::string descrizione, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro x;
        x.nome = nome;
        x.tipo = TipoParametro::Valore;
        x.forma = FormaValore::Testo;
        x.obbligatorio = obbligatorio;
        x.descrizione = std::move(descrizione);
        x.applica = applica;
        return x;
    };
    const auto data = [](std::string descrizione) {
        DefinizioneParametro d;
        d.nome = "--data";
        d.tipo = TipoParametro::Valore;
        d.forma = FormaValore::Data;
        d.obbligatorio = true;
        d.descrizione = std::move(descrizione);
        d.applica = [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); };
        return d;
    };
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa del secondo argomento: con --scrivi le "
                                                  "schede si scrivono nel pacchetto e nella cassaforte; senza, si vedono soltanto "
                                                  "(anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        p.push_back(parametro_codice("--profilo", "Il profilo delle schede (codice di profili_schede.json).", true,
                                     [](Parametri& par, const std::string& v) { par.profilo = v; }));
        p.push_back(parametro_codice("--contratto", "Il contratto dei servizi fatti dalle schede (contratti.json), del committente del "
                                                    "profilo.",
                                     true, [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(data("La presa in carico, scritta dall'utente (il programma non usa l'orologio): una scheda con l'attivazione da "
                         "questo giorno in poi vale dall'attivazione; prima, serve una scelta (--validita)."));
        p.push_back(testo("--riferimento", true,
                          "Il riferimento delle schede (es. la mail del committente). Dato comune: senza nomi di persone.",
                          [](Parametri& par, const std::string& v) { par.riferimento = v; }));
        p.push_back(testo("--validita", false,
                          "Da quando valgono le schede del file con l'attivazione prima della presa in carico: attivazione, "
                          "presa-in-carico oppure una data AAAA-MM-GG. Senza, quelle schede si fermano: il programma non sceglie.",
                          [](Parametri& par, const std::string& v) { par.validita = v; }));
        p.push_back(testo("--validita-scheda", false,
                          "La scelta per una o piu' schede, che vince su --validita: Nr=valore, separate da \";\" (es. \"4000123/3=2026-11-20\"); "
                          "una data vale anche per una scheda con l'attivazione dopo la presa in carico. Un Nr che non e' nel file e' un "
                          "errore (niente letto); per una scheda uguale all'ultima versione la scelta non serve, e l'uscita lo dice.",
                          [](Parametri& par, const std::string& v) { par.validita_schede = v; }));
        c.push_back({"leggi-schede",
                     "Legge le schede dei servizi del committente copiate nel modello Excel (.xlsx) di K-Zero, con il profilo delle schede "
                     "dei dati: ogni scheda diventa un servizio, un gruppo, una corsa e un calendario, controllati con i totali della "
                     "scheda (una scheda che non torna si ferma, le altre vanno avanti). Lo stesso ID gia' nel pacchetto = versione nuova "
                     "della stessa scheda, dalla data scelta: i giorni prima non cambiano mai; una scheda uguale all'ultima versione non "
                     "fa niente, prima di ogni scelta della data (rileggere il file intero e' normale), tranne aggiungere alla sua copia "
                     "il mezzo della scheda che le mancava. Senza --scrivi mostra soltanto cosa "
                     "cambierebbe (scrive solo la voce del registro); con --scrivi scrive nel pacchetto e nella cassaforte, dopo aver "
                     "riaperto in memoria il pacchetto nuovo. Serve chi ha i dati personali e particolari. Del file si tiene solo "
                     "l'impronta.",
                     {{"file", "Il file Excel (.xlsx) con le schede copiate, che non si modifica mai."},
                      {"cartella", "Cartella del pacchetto chiuso."}},
                     p, Schema{"schede", 5}, esegui_leggi_schede});
    }
    {
        // Senza --includi-dati-* (K-046, D2): l'uscita ha solo codici, non c'e' niente da mostrare.
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true)};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi la scheda si "
                                                  "toglie; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        p.push_back(testo("--scheda", true, "La scheda da togliere: il suo codice nel registro (es. SCH-4000123-3) o il suo ID.",
                          [](Parametri& par, const std::string& v) { par.scheda = v; }));
        p.push_back(testo("--riferimento", true, "Perche' si toglie (es. \"scheda copiata per errore\"). Dato comune: senza nomi di persone.",
                          [](Parametri& par, const std::string& v) { par.riferimento = v; }));
        p.push_back(data("La data, scritta dall'utente (il programma non usa l'orologio)."));
        DefinizioneParametro t;
        t.nome = "--tutte";
        t.tipo = TipoParametro::Interruttore;
        t.descrizione = "Toglie tutte le versioni della scheda (senza: solo l'ultima, e la versione di prima riprende la sua fine).";
        t.applica = [](Parametri& par, const std::string&) { par.tutte = true; };
        p.push_back(t);
        c.push_back({"togli-scheda",
                     "Toglie una scheda scritta per errore: l'ultima versione (servizio, gruppo, corsa, calendario), e la versione di "
                     "prima riprende la fine che aveva; con --tutte tutte le versioni. Restano scritti nel registro delle schede il "
                     "riferimento e la data. Non toglie una corsa usata da un turno o da un blocco. Stessa scrittura e stessi permessi "
                     "di kzero leggi-schede; senza --scrivi mostra soltanto cosa cambierebbe.",
                     {{"cartella", "Cartella del pacchetto chiuso."}}, p, Schema{"togli_scheda", 1}, esegui_togli_scheda});
    }
    return c;
}

// --- Punti degli utenti dell'elenco (K-027) -----------------------------------------------------------------------------

DefinizioneParametro parametro_data_valore(const char* nome, bool obbligatorio, std::string descrizione,
                                           void (*applica)(Parametri&, const std::string&)) {
    DefinizioneParametro d;
    d.nome = nome;
    d.tipo = TipoParametro::Valore;
    d.forma = FormaValore::Data;
    d.obbligatorio = obbligatorio;
    d.descrizione = std::move(descrizione);
    d.applica = applica;
    return d;
}

std::vector<DefinizioneComando> comandi_punti() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, livello completo, per scrivere)."}};
    // I comandi che scrivono: come le modifiche a mano dell'elenco (K-020), con l'anteprima senza --scrivi.
    const auto base_scrittura = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive nella "
                                                  "cassaforte; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento " + di_che + " (es. la mail del committente, chi l'ha detto). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data scritta da chi lo scrive (il programma non usa l'orologio).",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    const auto utente_elenco = [](bool obbligatorio) {
        return parametro_codice("--utente-elenco", "Il codice dell'utente dell'elenco (es. U-000012).", obbligatorio,
                                [](Parametri& par, const std::string& v) { par.utente_elenco = v; });
    };
    const auto tratta = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--tratta", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.tratta = v; });
    };
    const auto dal = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--dal", obbligatorio, std::move(descrizione),
                                     [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(dal(true, "Il giorno della proposta: le schede in vigore quel giorno, e gli utenti senza un punto quel giorno."));
        p.push_back(utente_elenco(false));
        p.push_back(tratta(false, "Solo questa tratta (sigla del profilo, es. AM)."));
        DefinizioneParametro t;
        t.nome = "--tutti";
        t.tipo = TipoParametro::Interruttore;
        t.descrizione = "Propone anche per chi ha gia' un punto quel giorno (per vedere se la proposta e' diversa).";
        t.applica = [](Parametri& par, const std::string&) { par.tutti = true; };
        p.push_back(t);
        c.push_back({"proponi-punti",
                     "Propone il punto (la scheda e il passaggio) di ogni utente dell'elenco con diritto al servizio e una tratta della nostra "
                     "azienda senza punto: dalla fermata indicata nell'elenco, poi dallo stradario dell'azienda (la prima fonte con almeno un "
                     "candidato); per ogni giorno della settimana in cui viaggia, le schede del committente con il contratto dell'azienda della "
                     "tratta, del suo verso, in vigore quel giorno, che passano dal luogo e dalla sua scuola, con l'orario compatibile con le "
                     "attese del pacchetto. Piu' candidati: elencati, nessuna scelta. Non scrive niente: stampa le righe pronte per kzero "
                     "conferma-punti. Con un pacchetto chiuso serve chi ha i dati personali e particolari (lo stradario guarda le case).",
                     cartella, p, Schema{"proposte_punti", 1}, esegui_proponi_punti});
    }
    {
        auto p = base_scrittura("del punto");
        p.push_back(utente_elenco(true));
        p.push_back(tratta(true, "La tratta del punto (sigla del profilo, es. AM): una tratta della nostra azienda nei percorsi dell'utente."));
        p.push_back(dal(true, "Da quando vale il punto: chiude il punto di prima al giorno prima; i giorni prima non cambiano mai."));
        c.push_back({"assegna-punto",
                     "Scrive a mano il punto di un utente per una tratta, da un giorno: la scheda (codice o ID) e il passaggio (il luogo e la "
                     "volta: una scheda puo' passare due volte dallo stesso luogo), per tutti i giorni o per alcuni giorni della settimana. "
                     "Una voce nuova dal giorno D chiude quella di prima; le voci da D in poi restano scritte, sostituite. Luoghi diversi "
                     "(doppia tratta) solo con il consenso del committente. I valori sull'ingresso standard (mai come parametri), una riga per "
                     "regola: \"punto: <scheda> / <luogo> [/ <volta>] [/ <giorni>]\", \"consenso: ...\", oppure \"nessuno\" (da quel giorno "
                     "nessun punto). Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"punti", 1}, esegui_assegna_punto});
    }
    {
        auto p = base_scrittura("della conferma");
        p.push_back(dal(true, "Il giorno della proposta confermata, e da quando valgono i punti."));
        c.push_back({"conferma-punti",
                     "Conferma i punti proposti da kzero proponi-punti: una riga per punto sull'ingresso standard, come la stampa la proposta "
                     "(\"<utente> <tratta>: <scheda> / <luogo> / <volta> [/ <giorni>]\"). Ogni riga deve essere ancora un candidato della "
                     "proposta di quel giorno, altrimenti niente si scrive (un punto scelto a mano: kzero assegna-punto). Nessuna conferma "
                     "\"di tutto\": una riga, una conferma. Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa "
                     "cambierebbe.",
                     cartella, p, Schema{"punti", 1}, esegui_conferma_punti});
    }
    {
        auto p = base_scrittura("del periodo");
        p.push_back(utente_elenco(true));
        p.push_back(tratta(false, "Solo questa tratta (sigla del profilo); senza, tutte le tratte della nostra azienda."));
        p.push_back(dal(false, "Primo giorno in cui non frequenta (per aggiungere il periodo, o per --togli: quale periodo)."));
        DefinizioneParametro a = parametro_data_valore("--al", false, "Ultimo giorno in cui non frequenta; senza, il periodo resta aperto.",
                                                       [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); });
        a.incompatibili = {"--fino-al", "--togli"};
        p.push_back(a);
        DefinizioneParametro f = parametro_data_valore("--fino-al", false, "Chiude il periodo aperto: l'ultimo giorno in cui non frequenta.",
                                                       [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); });
        f.incompatibili = {"--al", "--togli"};
        p.push_back(f);
        DefinizioneParametro t;
        t.nome = "--togli";
        t.tipo = TipoParametro::Interruttore;
        t.incompatibili = {"--al", "--fino-al"};
        t.descrizione = "Toglie il periodo che comincia il giorno --dal (scritto per errore).";
        t.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        p.push_back(t);
        c.push_back({"non-frequenta",
                     "Segna che un utente iscritto e attivo al momento non usa il mezzo (non frequenta) in un periodo (dal, al facoltativo), "
                     "senza toglierlo dall'elenco: non conta nei numeri del confronto con le schede, e il suo punto resta (quando riprende, "
                     "sale li'); chi non c'e' piu' si toglie dall'elenco (kzero togli-da-elenco). Il motivo e' una scelta "
                     "fissa sull'ingresso standard (\"motivo: famiglia\", altro_mezzo, assente o altro) con una nota facoltativa "
                     "(\"nota: ...\", dato personale). Con --fino-al chiude il periodo aperto; con --togli e --dal toglie un periodo scritto per "
                     "errore. Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"punti", 1}, esegui_non_frequenta});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(parametro_codice("--scheda", "Solo questa scheda (codice del registro, es. SCH-4000123-3).", false,
                                     [](Parametri& par, const std::string& v) { par.scheda = v; }));
        p.push_back(dal(false, "Primo giorno del confronto (con --al); senza, il periodo del pacchetto."));
        p.push_back(parametro_data_valore("--al", false, "Ultimo giorno del confronto (con --dal).",
                                          [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); }));
        c.push_back({"confronta-schede",
                     "Confronta i punti degli utenti con i numeri delle schede: per ogni versione di scheda, giorno della settimana e periodo, "
                     "chi sale e chi scende a ogni passaggio (attivi e sospesi sbloccati quel giorno, meno chi non frequenta) contro St. Car. e "
                     "St. Scar. (l'accompagnatore tolto), anche alla scuola di scarico; i \"doppi\"; chi non frequenta e chi non e' contato; gli "
                     "avvisi (in testa gli utenti con diritto senza punto). Non corregge niente.",
                     cartella, p, Schema{"confronto_schede", 3}, esegui_confronta_schede});
    }
    return c;
}

// K-028: i posti liberi per giro. I due comandi che scrivono come quelli dei punti (pacchetto chiuso, anteprima senza --scrivi, i valori
// sull'ingresso standard); il resoconto legge soltanto.
std::vector<DefinizioneComando> comandi_posti() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, per scrivere)."}};
    const auto dal = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--dal", obbligatorio, std::move(descrizione),
                                     [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    const auto scheda = [](std::string descrizione) {
        return parametro_codice("--scheda", std::move(descrizione), false, [](Parametri& par, const std::string& v) { par.scheda = v; });
    };
    const auto giro = []() {
        return parametro_codice("--giro", "Il numero del giro della scheda (da 1, nella versione in vigore il giorno --dal; con --fino-al, quel giorno).",
                                false, [](Parametri& par, const std::string& v) {
                                    const bool cifre = !v.empty() && v.size() <= 2 &&
                                                       std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
                                    par.giro = cifre ? std::stoi(v) : -1;
                                    if (par.giro == 0) par.giro = -1;
                                });
    };
    const auto base_scrittura = [&](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive nella "
                                                  "cassaforte; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.incompatibili = {"--togli", "--fino-al"};
        r.descrizione = "Il riferimento " + di_che + " (es. chi l'ha decisa e quando), obbligatorio per una voce nuova. Dato comune: senza nomi di "
                        "persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        DefinizioneParametro d = parametro_data_valore("--data", false, "La data scritta da chi la scrive (il programma non usa l'orologio), "
                                                       "obbligatoria per una voce nuova.",
                                                       [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); });
        d.incompatibili = {"--togli", "--fino-al"};
        p.push_back(d);
        DefinizioneParametro da = parametro_data_valore("--dal", false, "Da quando vale la voce nuova; con --togli, quale voce togliere (quella che "
                                                        "comincia quel giorno).",
                                                        [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
        da.incompatibili = {"--fino-al"};
        p.push_back(da);
        DefinizioneParametro al = parametro_data_valore("--al", false, "L'ultimo giorno in cui vale la voce nuova; senza, senza fine.",
                                                        [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); });
        al.incompatibili = {"--togli", "--fino-al"};
        p.push_back(al);
        DefinizioneParametro f = parametro_data_valore("--fino-al", false, "Chiude la voce che vale quel giorno: e' l'ultimo giorno in cui vale (i "
                                                       "giorni prima non cambiano).",
                                                       [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); });
        f.incompatibili = {"--togli", "--dal", "--al", "--riferimento", "--data"};
        p.push_back(f);
        DefinizioneParametro t;
        t.nome = "--togli";
        t.tipo = TipoParametro::Interruttore;
        t.incompatibili = {"--al", "--fino-al", "--riferimento", "--data"};
        t.descrizione = "Toglie la voce che comincia il giorno --dal (scritta per errore).";
        t.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        p.push_back(t);
        return p;
    };
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(scheda("Solo questa scheda (codice del registro, es. SCH-4000123-3, o ID): le altre contano lo stesso per chi e' a bordo."));
        p.push_back(dal(false, "Primo giorno del resoconto (con --al); senza, il periodo del pacchetto."));
        p.push_back(parametro_data_valore("--al", false, "Ultimo giorno del resoconto (con --dal).",
                                          [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); }));
        c.push_back({"posti-liberi",
                     "Il resoconto dei posti liberi per giro, da dare alla Provincia: per ogni scheda, versione, giro (il giro finisce allo "
                     "scarico a scuola, mai quando a bordo non c'e' nessuno), giorno della settimana e periodo, l'ora di partenza e di arrivo, "
                     "il mezzo della scheda e i suoi posti, il limite dell'azienda (e da quale livello), chi e' a bordo secondo la scheda e "
                     "secondo i punti degli utenti (attivi, sbloccati, doppie, accompagnatore, da altre schede), i posti liberi (tutti e due, "
                     "e il numero piu' prudente) e lo stato (dentro, da decidere, deciso, grave, non calcolabili), con gli avvisi. Legge "
                     "soltanto; i nomi solo con --includi-dati-personali.",
                     cartella, p, Schema{"posti_liberi", 4}, esegui_posti_liberi});
    }
    {
        auto p = base_scrittura("del limite");
        p.push_back(parametro_codice("--mezzo", "Limite per un mezzo (mezzi.json): il valore di partenza per le schede con quel mezzo.", false,
                                     [](Parametri& par, const std::string& v) { par.mezzo = v; }));
        p.push_back(parametro_codice("--servizio", "Limite per un servizio del committente (il numero prima della barra del Nr), con --committente: "
                                     "tutte le sue schede, anche quelle del periodo dopo.",
                                     false, [](Parametri& par, const std::string& v) { par.servizio = v; }));
        p.push_back(parametro_codice("--committente", "Il committente del servizio (con --servizio).", false,
                                     [](Parametri& par, const std::string& v) { par.committente = v; }));
        p.push_back(scheda("Limite per un giro solo di questa scheda (codice del registro o ID), con --giro."));
        p.push_back(giro());
        c.push_back({"limite-posti",
                     "Scrive il limite dei posti dell'azienda (facoltativo; senza, valgono i posti del mezzo della scheda): per un mezzo "
                     "(--mezzo), per un servizio del committente (--servizio e --committente) o per un giro (--scheda e --giro), con le date "
                     "(--dal, --al facoltativo). Vince il piu' preciso: giro, servizio, mezzo. L'accompagnatore e chi viene da altre schede "
                     "sono dentro il limite; mai sopra i posti del mezzo. I posti sull'ingresso standard (mai come parametri): \"posti: 15\" "
                     "e, se serve, \"nota: ...\". Con --fino-al chiude la voce che vale quel giorno; con --togli e --dal toglie una voce "
                     "scritta per errore. Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"decisione_giro", 2}, esegui_limite_posti});
    }
    {
        auto p = base_scrittura("della scelta");
        p.push_back(scheda("La scheda del giro (codice del registro o ID)."));
        p.push_back(giro());
        c.push_back({"scelta-giro",
                     "Scrive la scelta dell'azienda per un giro oltre il limite o oltre i posti del mezzo, per un periodo (--dal, --al "
                     "facoltativo): una delle tre strade sull'ingresso standard, \"strada: secondo_giro\", \"strada: mezzo_piu_grande\" (con, "
                     "se si sa, \"mezzo: ...\") o \"strada: salgono_tutti\" (per ora salgono tutti: rifiutata oltre i posti del mezzo). "
                     "Mai una scelta automatica: la scrive una persona, con --riferimento e --data; l'utente che la scrive resta nella scelta. "
                     "La scheda non cambia: la scelta serve alle schede proposte e al calcolo. Con --fino-al chiude la scelta che vale quel "
                     "giorno; con --togli e --dal toglie una scelta scritta per errore. Serve chi ha i dati personali e particolari; senza "
                     "--scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, Schema{"decisione_giro", 2}, esegui_scelta_giro});
    }
    return c;
}

// K-029: le schede della ditta. I comandi che scrivono come quelli dei punti e dei posti (pacchetto chiuso, i permessi dei dati personali e
// particolari, i valori sull'ingresso standard, --riferimento e --data obbligatori, anteprima senza --scrivi); l'elenco e il riepilogo
// leggono soltanto.
std::vector<DefinizioneComando> comandi_ditta() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, per scrivere)."}};
    const Schema uscita{"scheda_ditta", 2};
    const auto scheda = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--scheda", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.scheda = v; });
    };
    const auto versione = [&](std::string descrizione) {
        DefinizioneParametro d = parametro_codice("--versione", std::move(descrizione), false,
                                                  [](Parametri& par, const std::string& v) {
                                                      const bool cifre = !v.empty() && v.size() <= 5 &&
                                                                         std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
                                                      par.versione = cifre ? std::stoi(v) : -1;
                                                      if (par.versione == 0) par.versione = -1;
                                                  });
        return d;
    };
    const auto dal = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--dal", obbligatorio, std::move(descrizione),
                                     [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    const auto base_scrittura = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive nella "
                                                  "cassaforte; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento " + di_che + " (es. la mail, la riunione, la telefonata). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data scritta da chi lo scrive (il programma non usa l'orologio).",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    {
        auto p = base_scrittura("della scheda nuova");
        // Senza --includi-dati-* (K-046, D2): una scheda nuova e' in bozza, non conta nei posti e non ha legami: non c'e' niente da mostrare.
        p.erase(std::remove_if(p.begin(), p.end(), [](const DefinizioneParametro& x) { return x.nome.rfind("--includi-dati-", 0) == 0; }), p.end());
        p.push_back(parametro_codice("--contratto", "Il contratto della scheda (contratti.json): il committente e l'azienda vengono da li'.", true,
                                     [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(parametro_codice("--copia", "La scheda da copiare (codice o ID): una scheda del committente o un'altra scheda della ditta. Senza, "
                                     "la scheda si scrive da zero con tutti i valori sull'ingresso standard.",
                                     false, [](Parametri& par, const std::string& v) { par.copia = v; }));
        p.push_back(versione("Con --copia: la versione da copiare (senza: l'ultima)."));
        c.push_back({"nuova-scheda-ditta",
                     "Scrive una scheda nuova della ditta, versione 1 in bozza, dentro un contratto: da zero (tutti i valori sull'ingresso standard, "
                     "una riga per valore: verso, scuole, periodo, cadenza, giorni o date, calendario, liberta, tipo, le fermate) oppure copiando "
                     "una versione di una scheda del committente o di un'altra scheda della ditta (--copia), con le modifiche sull'ingresso. Il "
                     "codice (SD-000001...) lo da' il programma. La copia e' indipendente e scrive da dove viene; il legame con la scheda del "
                     "committente non lo scrive mai (kzero lega-scheda-ditta). Una scheda che non torna non si scrive. Serve chi ha i dati "
                     "personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_nuova_scheda_ditta});
    }
    {
        auto p = base_scrittura("della modifica");
        p.push_back(scheda(true, "La scheda della ditta (codice, es. SD-000001)."));
        p.push_back(versione("Solo per aprire una versione nuova: la versione da copiare (senza: l'ultima, anche respinta o ritirata)."));
        c.push_back({"cambia-scheda-ditta",
                     "Cambia a mano una scheda della ditta, anche a pezzi (una fermata aggiunta, tolta, spostata; un orario; i numeri; i km; il "
                     "mezzo; i giorni; il periodo), con i valori sull'ingresso standard. Su una versione in bozza la cambia; su una mandata rifiuta "
                     "(prima ritirata, poi una versione nuova); se non c'e' una versione aperta, apre una versione nuova della stessa scheda in "
                     "bozza, copia dell'ultima (o di --versione). I giorni in cui conta una versione accettata non cambiano. Una scheda che non "
                     "torna non si scrive. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_cambia_scheda_ditta});
    }
    {
        auto p = base_scrittura("del passaggio di stato");
        p.push_back(scheda(true, "La scheda della ditta (codice, es. SD-000001)."));
        DefinizioneParametro st = parametro_codice("--stato", "Il nuovo stato della versione aperta: mandata, accettata (con --dal), respinta, "
                                                   "ritirata.", false, [](Parametri& par, const std::string& v) { par.stato = v; });
        st.incompatibili = {"--togli"};
        p.push_back(st);
        p.push_back(dal(false, "Con lo stato accettata: da quando vale (dentro il periodo della scheda; anche prima della data della decisione, e "
                               "l'anteprima dice quante giornate cambiano)."));
        DefinizioneParametro t;
        t.nome = "--togli";
        t.tipo = TipoParametro::Interruttore;
        t.incompatibili = {"--stato"};
        t.descrizione = "Toglie l'ultimo stato scritto per errore (mai la bozza: per quella c'e' kzero togli-scheda-ditta).";
        t.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        p.push_back(t);
        c.push_back({"stato-scheda-ditta",
                     "Scrive il passaggio di stato della versione aperta di una scheda della ditta, scelto sempre a mano: bozza -> mandata (sull'"
                     "ingresso \"come: ...\" e \"a chi: ...\"), accettata (con --dal, e \"come: ...\"), ritirata; mandata -> accettata, "
                     "respinta, ritirata. Respinta e ritirata sono finali per la versione (dopo si apre una versione nuova). Conta nei conti solo "
                     "una versione accettata, dal giorno da cui vale: se e' legata, da quel giorno prende il posto della scheda del committente "
                     "(che non cambia, ed esce dai conti in quei giorni); l'anteprima lo dice. Nessuno stato cambia da solo. Serve chi ha i dati "
                     "personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_stato_scheda_ditta});
    }
    {
        auto p = base_scrittura("del legame");
        p.push_back(scheda(true, "La scheda della ditta (codice, es. SD-000001)."));
        p.push_back(parametro_codice("--committente", "La scheda del committente di cui prende il posto (codice del registro o ID).", true,
                                     [](Parametri& par, const std::string& v) { par.committente = v; }));
        p.push_back(dal(false, "Su una scheda gia' accettata: da quando ne prende il posto (con --togli: da quando non piu')."));
        DefinizioneParametro t;
        t.nome = "--togli";
        t.tipo = TipoParametro::Interruttore;
        t.descrizione = "Toglie il legame (su una scheda accettata dal giorno --dal).";
        t.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        p.push_back(t);
        c.push_back({"lega-scheda-ditta",
                     "Scrive a mano il legame: questa scheda della ditta prende il posto di quella scheda del committente (stesso committente, stessa "
                     "azienda, stesso verso). Mai indovinato. Su una scheda in bozza o mandata vale da quando sara' accettata; su una accettata da "
                     "--dal. Mostra le differenze tra le due schede. Senza legame la scheda della ditta e' un giro in piu'. Serve chi ha i dati "
                     "personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_lega_scheda_ditta});
    }
    {
        auto p = base_scrittura("della scelta");
        p.push_back(scheda(true, "La scheda della ditta (codice, es. SD-000001)."));
        p.push_back(parametro_codice("--committente", "La scheda del committente legata (codice del registro o ID).", true,
                                     [](Parametri& par, const std::string& v) { par.committente = v; }));
        p.push_back(dal(true, "Da quando vale la scelta (i giorni prima non cambiano)."));
        c.push_back({"quale-vale",
                     "Sceglie quale scheda vale tra due schede legate negli stessi giorni (avviso K-CTR-201: una versione della scheda del "
                     "committente letta dopo), da --dal: \"vale: ditta\" (continua la scheda della ditta) o \"vale: committente\" (la scheda della "
                     "ditta esce dai conti e tornano le schede del committente di cui prendeva il posto) sull'ingresso standard. Mai una scelta "
                     "automatica; fino alla scelta conta la scheda della ditta. Serve chi ha i dati personali e particolari; senza --scrivi mostra "
                     "soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_quale_vale});
    }
    {
        auto p = base_scrittura("del togliere");
        p.push_back(scheda(true, "La scheda della ditta (codice, es. SD-000001)."));
        DefinizioneParametro t;
        t.nome = "--tutte";
        t.tipo = TipoParametro::Interruttore;
        t.descrizione = "Toglie tutte le versioni della scheda (senza: solo l'ultima, e la versione accettata di prima riprende la sua fine).";
        t.applica = [](Parametri& par, const std::string&) { par.tutte = true; };
        p.push_back(t);
        c.push_back({"togli-scheda-ditta",
                     "Toglie una scheda della ditta scritta per errore: l'ultima versione (con il suo servizio, gruppo, corsa e calendario, se era "
                     "accettata), e la versione accettata di prima riprende la fine che aveva; con --tutte tutte le versioni. Il codice non si da' "
                     "piu'. Non toglie una corsa usata da un turno o da un blocco. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_togli_scheda_ditta});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(parametro_codice("--contratto", "Solo le schede di questo contratto.", false,
                                     [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(parametro_codice("--stato", "Solo le schede con l'ultima versione in questo stato: bozza, mandata, accettata, respinta, ritirata.",
                                     false, [](Parametri& par, const std::string& v) { par.stato = v; }));
        c.push_back({"schede-ditta",
                     "L'elenco delle schede della ditta: per ognuna il contratto, da dove viene, i legami, le scelte e, per ogni versione, gli stati "
                     "(con le date) e i giorni in cui conta. Bozza, mandata, respinta e ritirata non contano mai. Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"elenco_schede_ditta", 1}, esegui_schede_ditta});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(scheda(true, "La scheda (della ditta o del committente): codice o ID."));
        p.push_back(versione("La versione (senza: quella in vigore il giorno --dal, o l'ultima)."));
        p.push_back(parametro_codice("--confronta", "Un'altra scheda (o la stessa, con --versione-confronto): solo cosa cambia.", false,
                                     [](Parametri& par, const std::string& v) { par.confronta = v; }));
        p.push_back(parametro_codice("--versione-confronto", "La versione della scheda di --confronta (senza: quella in vigore, o l'ultima).", false,
                                     [](Parametri& par, const std::string& v) {
                                         const bool cifre = !v.empty() && v.size() <= 5 &&
                                                            std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
                                         par.versione_confronto = cifre ? std::stoi(v) : -1;
                                         if (par.versione_confronto == 0) par.versione_confronto = -1;
                                     }));
        p.push_back(dal(false, "Primo giorno dei giri e dei punti del riepilogo (con --al); senza, il periodo della versione."));
        p.push_back(parametro_data_valore("--al", false, "Ultimo giorno (con --dal).",
                                          [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); }));
        c.push_back({"riepilogo-scheda",
                     "Il riepilogo di una scheda (della ditta o del committente) da copiare in una mail: verso, giorni, periodo, mezzo; le fermate "
                     "in ordine con orario, salgono e scendono; per giro a bordo e posti liberi; stato e legame. Con --confronta solo cosa cambia. "
                     "Con --includi-dati-personali, per ogni fermata gli utenti con il punto li' (nome, via, scuola, tratta). Per una versione non "
                     "accettata i giri e i posti \"come se fosse accettata\". Nessun invio, nessun modulo, nessun testo di mail: solo i dati. "
                     "Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"riepilogo_scheda", 1}, esegui_riepilogo_scheda});
    }
    return c;
}

// K-047: i turni. Come le linee: pacchetto chiuso per scrivere, i due permessi, i valori sull'ingresso standard, anteprima senza --scrivi. Il QUANDO sta nei parametri.
std::vector<DefinizioneComando> comandi_turni() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, per scrivere)."}};
    const Schema uscita{"turno", 2};
    const auto interruttore = [](const char* nome, std::string descrizione, std::vector<std::string> incompatibili, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro t;
        t.nome = nome;
        t.tipo = TipoParametro::Interruttore;
        t.incompatibili = std::move(incompatibili);
        t.descrizione = std::move(descrizione);
        t.applica = applica;
        return t;
    };
    const auto accetta = [&] {
        return interruttore("--accetta-errori",
                            "Scrive anche se il pacchetto avrebbe un errore nuovo tra due turni (la stessa corsa, la stessa persona o lo stesso mezzo in due posti, un pezzo di corsa che manca) o un "
                            "altro errore nei dati: kzero giornata resta ferma finche' non lo si chiude, e l'uscita dice come. Mai per un errore dentro il turno, ne' per un'assegnazione in un "
                            "giorno senza il turno.",
                            {}, [](Parametri& par, const std::string&) { par.accetta_errori = true; });
    };
    const auto scrittura = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true), parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento " + di_che + " (es. la riunione, la lettera del committente). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data di oggi, scritta dall'utente (il programma non usa l'orologio): i giorni prima sono \"gia' passati\".",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    const auto turno = [](std::string descrizione, bool obbligatorio = true) {
        return parametro_codice("--turno", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.turno = v; });
    };
    const auto dal = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--dal", obbligatorio, std::move(descrizione), [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    const auto al = [](std::string descrizione) {
        return parametro_data_valore("--al", false, std::move(descrizione), [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); });
    };
    const auto giorni = [](std::string descrizione) {
        DefinizioneParametro g;
        g.nome = "--giorni";
        g.tipo = TipoParametro::Valore;
        g.forma = FormaValore::Testo;
        g.descrizione = std::move(descrizione);
        g.applica = [](Parametri& par, const std::string& v) { par.giorni = v; };
        return g;
    };
    const auto versione = [](std::string descrizione) {
        return parametro_codice("--versione", std::move(descrizione), false, [](Parametri& par, const std::string& v) {
            const bool cifre = !v.empty() && v.size() <= 5 && std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
            par.versione = cifre ? std::stoi(v) : -1;
            if (par.versione == 0) par.versione = -1;
        });
    };
    const auto azienda = [](std::string descrizione) {
        return parametro_codice("--azienda", std::move(descrizione), false, [](Parametri& par, const std::string& v) { par.azienda = v; });
    };
    const std::string anteprima = " Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.";
    const std::string quanto = " Dice, prima e dopo, inizio, fine, durata, km a pieno e a vuoto, le giornate che cambiano e quelle gia' passate, le corse che restano senza turno e i problemi nuovi.";
    {
        auto p = scrittura("del turno nuovo");
        p.push_back(turno("Il codice del turno nuovo, scelto da chi scrive (es. T-MATTINA): resta lo stesso per tutta la vita del turno. Un codice gia' usato, anche da un turno tolto, si rifiuta."));
        p.push_back(azienda("L'azienda del turno (con --copia, senza, quella del turno copiato); poi non si cambia."));
        p.push_back(parametro_codice("--ruolo", "Il ruolo di chi fa il turno: autista, assistente (a bordo) o secondo-autista (con --copia, senza, quello del turno copiato); poi non si cambia.", false,
                                     [](Parametri& par, const std::string& v) { par.ruolo = v; }));
        p.push_back(dal(false, "Il primo giorno del turno; senza, dall'inizio."));
        p.push_back(al("L'ultimo giorno del turno; senza, senza fine."));
        p.push_back(giorni("I giorni della settimana, dentro il calendario (es. \"lunedi, mercoledi\"); senza, tutti."));
        p.push_back(parametro_codice("--copia", "Il turno da cui copiare il contenuto: sull'ingresso si scrive solo quello che cambia.", false,
                                     [](Parametri& par, const std::string& v) { par.copia = v; }));
        p.push_back(versione("Con --copia: la versione da copiare (serve se il turno ne ha piu' d'una)."));
        p.push_back(accetta());
        c.push_back({"nuovo-turno",
                     "Scrive un turno nuovo. Sull'ingresso \"nome\", \"calendario\", \"mezzo\" (un codice, abituale, da assegnare o nessuno), \"inizio\", \"fine\" (i luoghi), una riga \"corsa: "
                     "CODICE / da LUOGO / a LUOGO\" per corsa o pezzo di corsa e una \"attivita: TIPO / LUOGO / verso LUOGO / HH:MM-HH:MM / km vuoti N\" per attivita' (anche \"calendario\", "
                     "\"giorni\", \"serve a CORSA\", \"nota\"), \"competenze\", \"nota\". L'ordine lo mette il programma, dagli orari. Chi lo fa si scrive ancora a mano (rotazioni, servizi "
                     "fissi, assegnazioni)." + anteprima,
                     cartella, p, uscita, esegui_turno});
    }
    {
        auto p = scrittura("del cambio");
        p.push_back(turno("Il turno (codice)."));
        p.push_back(dal(true, "Il primo giorno del cambio: i giorni prima non cambiano mai."));
        p.push_back(al("L'ultimo giorno del cambio; senza, fino alla fine della versione che si cambia."));
        p.push_back(giorni("Solo in questi giorni della settimana (es. \"martedi\"): gli altri restano com'erano."));
        p.push_back(versione("Quale versione cambiare, se in quel periodo ne valgono piu' d'una (il messaggio le elenca, con il comando pronto)."));
        p.push_back(accetta());
        c.push_back({"cambia-turno",
                     "Cambia un turno da una data: una versione nuova, dal contenuto di quella che vale quei giorni, con solo le cose che cambiano sull'ingresso: i campi di kzero nuovo-turno, o le "
                     "modifiche a pezzi \"aggiungi corsa\", \"aggiungi attivita\", \"togli: VUOTO 07:35\", \"sostituisci VUOTO 07:35: attivita: ...\", \"orario: VUOTO 07:35 / 07:40-07:50\". Il "
                     "programma sistema da solo le date e i giorni delle altre versioni." + quanto + anteprima,
                     cartella, p, uscita, esegui_turno});
    }
    {
        auto p = scrittura("della correzione");
        p.push_back(turno("Il turno (codice)."));
        p.push_back(versione("La versione scritta male (contenuto, \"dal\", \"al\", \"giorni\"). Senza, si corregge il nome del turno."));
        p.push_back(accetta());
        c.push_back({"correggi-turno",
                     "Corregge una versione di un turno scritta male, senza farne un'altra, anche nei giorni gia' passati (l'uscita dice quali cambiano). Le righe sono quelle di kzero cambia-turno, "
                     "piu' \"dal\", \"al\" e \"giorni\": i giorni lasciati tornano alla versione da cui era nata, e quelli in piu' si prendono solo da li'. Se un'altra versione ha ancora lo stesso "
                     "pezzo sbagliato lo dice, con il comando pronto. L'azienda e il ruolo non si cambiano." + quanto + anteprima,
                     cartella, p, uscita, esegui_turno});
    }
    {
        auto p = scrittura("della fine");
        p.push_back(turno("Il turno (codice)."));
        DefinizioneParametro d = dal(false, "Il primo giorno senza il turno.");
        d.incompatibili = {"--togli"};
        p.push_back(d);
        p.push_back(interruttore("--togli", "Annulla la fine: il turno torna com'era.", {"--dal"}, [](Parametri& par, const std::string&) { par.togli = true; }));
        p.push_back(accetta());
        c.push_back({"fine-turno",
                     "Scrive la fine di un turno: da quel giorno non c'e' piu', e i giorni gia' fatti restano. L'uscita dice l'ultimo giorno con il turno. Si rifiuta se da quel giorno ha "
                     "un'assegnazione del singolo giorno, con le date. Con --togli la annulla." + quanto + anteprima,
                     cartella, p, uscita, esegui_turno});
    }
    {
        auto p = scrittura("del togliere");
        p.push_back(turno("Il turno (codice)."));
        p.push_back(versione("Solo questa versione: i suoi giorni tornano a quella da cui era nata. Senza, tutto il turno."));
        p.push_back(accetta());
        c.push_back({"togli-turno",
                     "Toglie un turno scritto per errore, o una sua versione. Un turno nominato da una rotazione, da un servizio fisso, da un'assegnazione o da chi lo evita non si toglie: il messaggio "
                     "dice da chi. Il codice e il numero non si riusano. Un turno fatto davvero non si toglie: si chiude (kzero fine-turno)." + quanto + anteprima,
                     cartella, p, uscita, esegui_turno});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false), parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(turno("Solo questo turno.", false));
        p.push_back(azienda("Solo i turni di questa azienda."));
        p.push_back(parametro_data_valore("--data", false, "Solo quello che vale quel giorno: i turni che ci sono, con la loro versione e gli elementi di quel giorno.",
                                          [](Parametri& par, const std::string& v) { par.data = kzero::day_from_text(v); }));
        c.push_back({"turni",
                     "Elenca i turni: le versioni con i loro periodi, in quanti giorni c'e' ognuna, il mezzo, i luoghi e gli elementi in ordine, con ore, luoghi, km (\"non scritti\" se mancano, mai 0) e "
                     "come si indicano nei comandi. Legge soltanto, anche un pacchetto in chiaro.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"elenco_turni", 3}, esegui_turni});
    }
    return c;
}

// K-048: i preavvisi, le corse che potrebbero non farsi. Come i comandi delle linee e dei turni; l'elenco legge soltanto, anche un pacchetto in chiaro.
std::vector<DefinizioneComando> comandi_preavvisi() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, per scrivere)."}};
    const Schema uscita{"preavviso", 1};
    const auto scrittura = [] {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true), parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento (es. il bollettino, la mail, la telefonata). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data di oggi, scritta dall'utente (il programma non usa l'orologio): i fogli dei giorni prima non si ristampano.",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    const auto testo = [](const char* nome, std::string descrizione, bool obbligatorio, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro x;
        x.nome = nome;
        x.tipo = TipoParametro::Valore;
        x.forma = FormaValore::Testo;
        x.obbligatorio = obbligatorio;
        x.descrizione = std::move(descrizione);
        x.applica = applica;
        return x;
    };
    const std::string anteprima = " Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.";
    {
        auto p = scrittura();
        DefinizioneParametro corse = testo("--corse", "Una o piu' corse, separate da \";\": di linea con il codice CL-000001, fatte da una scheda con il codice della scheda, le altre con il codice della corsa.",
                                           false, [](Parametri& par, const std::string& v) { par.corse = v; });
        corse.incompatibili = {"--linee", "--lotto", "--azienda"};
        p.push_back(corse);
        DefinizioneParametro linee = testo("--linee", "Tutte le corse che fanno una di queste linee (es. \"LN-000001;LN-000002\").", false, [](Parametri& par, const std::string& v) { par.linee = v; });
        linee.incompatibili = {"--corse", "--lotto", "--azienda"};
        p.push_back(linee);
        DefinizioneParametro lotto = parametro_codice("--lotto", "Tutte le corse con un servizio di questo lotto.", false, [](Parametri& par, const std::string& v) { par.lotto = v; });
        lotto.incompatibili = {"--corse", "--linee", "--azienda"};
        p.push_back(lotto);
        DefinizioneParametro azienda = parametro_codice("--azienda", "Tutte le corse con un servizio di un contratto di questa azienda (\"domani neve\").", false,
                                                        [](Parametri& par, const std::string& v) { par.azienda = v; });
        azienda.incompatibili = {"--corse", "--linee", "--lotto"};
        p.push_back(azienda);
        p.push_back(parametro_data_valore("--dal", true, "Il primo giorno.", [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); }));
        p.push_back(parametro_data_valore("--al", true, "L'ultimo giorno: c'e' sempre.", [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); }));
        c.push_back({"nuovo-preavviso",
                     "Scrive un preavviso: delle corse, di linea, di scuola o di qualunque servizio, che in quei giorni potrebbero non farsi (neve, sciopero, un servizio in attesa di conferma), con "
                     "\"motivo: ...\" sull'ingresso. Non cambia niente: ne' corse, ne' orari, ne' km, ne' ore; chi le fa si presenta comunque. Accanto alla corsa e in testa al turno si legge \"POTREBBE NON "
                     "FARSI\". Vale anche per le versioni e le corse scritte dopo. Dice quali corse prende e in quanti giorni." + anteprima,
                     cartella, p, uscita, esegui_preavviso});
    }
    {
        auto p = scrittura();
        p.push_back(testo("--numero", "Il numero del preavviso (kzero preavvisi).", true, [](Parametri& par, const std::string& v) { par.numeri = v; }));
        c.push_back({"correggi-preavviso", "Corregge un preavviso: \"dal\", \"al\", \"motivo\" sull'ingresso. Le corse non si cambiano: si toglie e se ne scrive un altro." + anteprima, cartella, p, uscita,
                     esegui_preavviso});
    }
    {
        auto p = scrittura();
        p.push_back(testo("--numeri", "Il numero del preavviso, o piu' d'uno separati da \";\" (es. \"3;5\").", true, [](Parametri& par, const std::string& v) { par.numeri = v; }));
        c.push_back({"togli-preavviso", "Toglie uno o piu' preavvisi. I numeri non si riusano." + anteprima, cartella, p, uscita, esegui_preavviso});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false), parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(parametro_data_valore("--data", false, "Solo quelli che valgono quel giorno.", [](Parametri& par, const std::string& v) { par.data = kzero::day_from_text(v); }));
        c.push_back({"preavvisi", "Elenca i preavvisi: i giorni, il motivo, le corse che prendono e in quali giorni. Legge soltanto, anche un pacchetto in chiaro.", {{"cartella", kCartellaPacchetto}}, p,
                     Schema{"elenco_preavvisi", 1}, esegui_preavvisi});
    }
    return c;
}

// K-045: le linee. Come i comandi delle schede della ditta (pacchetto chiuso, i permessi dei dati personali e particolari, i valori
// sull'ingresso standard, --riferimento e --data obbligatori, anteprima senza --scrivi); l'elenco legge soltanto.
std::vector<DefinizioneComando> comandi_linee() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, per scrivere)."}};
    const Schema uscita{"linea", 4};
    const auto scrittura = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive; senza, si "
                                                  "vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento " + di_che + " (es. la mail, la riunione, la telefonata). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data di oggi, scritta dall'utente (il programma non usa l'orologio): i giorni prima sono \"gia' "
                                          "passati\".",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    const auto corsa = [] {
        return parametro_codice("--corsa", "La corsa di linea (codice, es. CL-000001).", true, [](Parametri& par, const std::string& v) { par.corsa = v; });
    };
    const auto linea = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--linea", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.linea = v; });
    };
    const auto lotto = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--lotto", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.lotto = v; });
    };
    const auto contratto = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--contratto", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.contratto = v; });
    };
    const auto versione = [](std::string descrizione) {
        return parametro_codice("--versione", std::move(descrizione), false, [](Parametri& par, const std::string& v) {
            const bool cifre = !v.empty() && v.size() <= 5 && std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
            par.versione = cifre ? std::stoi(v) : -1;
            if (par.versione == 0) par.versione = -1;
        });
    };
    const auto togli = [](std::string descrizione, std::vector<std::string> incompatibili) {
        DefinizioneParametro t;
        t.nome = "--togli";
        t.tipo = TipoParametro::Interruttore;
        t.incompatibili = std::move(incompatibili);
        t.descrizione = std::move(descrizione);
        t.applica = [](Parametri& par, const std::string&) { par.togli = true; };
        return t;
    };
    const std::string anteprima = " Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.";
    const auto righe_dei_turni = [] {
        DefinizioneParametro x;
        x.nome = "--righe";
        x.tipo = TipoParametro::Interruttore;
        x.descrizione = "Legge dall'ingresso le righe dei turni che seguono (K-049), es. \"turni: come proposto\", \"turno T-1: non la fa\", \"margine: accettato\". Senza, il comando non legge niente.";
        x.applica = [](Parametri& par, const std::string&) { par.righe_dei_turni = true; };
        return x;
    };
    const std::string seguono = " I turni che facevano la corsa la seguono con lo stesso comando (K-049); se un turno non puo' farla si scrive \"turno T-...: non la fa\", e se il punto di cambio non c'e' piu' "
                                "\"turno T-...: pezzo: da LUOGO / a LUOGO\". Un errore nato dai turni ferma il comando. Ci si ferma anche se gli orari attorno alla corsa non tornano piu', con una "
                                "proposta quando si puo': si conferma con \"turni: come proposto\", o si scrivono le ore (\"turno T-...: orario: VUOTO 05:50 / 05:45-05:53\").";
    {
        auto p = scrittura("della linea nuova");
        p.push_back(contratto(true, "Il contratto della linea (contratti.json); poi non si cambia."));
        c.push_back({"nuova-linea",
                     "Scrive una linea affidata dal committente (codice LN-000001, dato dal programma), dentro un contratto e, se serve, un lotto che c'e' "
                     "gia'. Sull'ingresso \"nome: ...\", \"lotto: ...\", \"codice esterno: sistema / tipo / codice\". Con anche le righe della corsa "
                     "(\"corsa: ...\", \"dal\", \"al\", \"calendario\", \"giorni\", una \"fermata: HH:MM / LUOGO\" per fermata) scrive insieme la sua corsa di "
                     "linea (CL-000001), e ne nascono il servizio, la corsa e i calendari." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della corsa nuova");
        c.push_back({"nuova-corsa-linea",
                     "Scrive una corsa di linea nuova su una o piu' linee gia' scritte: \"linea: LN-000001\", e con piu' linee il pezzo di ognuna (\"linea: "
                     "LN-000001 / da LUOGO / a LUOGO\"; la volta dopo il luogo se la corsa ci passa piu' volte). Ogni tratto della corsa sta in un pezzo, e in "
                     "uno solo. Le altre righe come kzero nuova-linea." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del cambio");
        p.push_back(corsa());
        p.push_back(parametro_data_valore("--dal", true, "Il primo giorno del cambio (anche prima di --data: l'uscita dice quante giornate passate cambiano).",
                                          [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); }));
        c.push_back({"cambia-corsa-linea",
                     "Cambia una corsa di linea da una data: una versione nuova, dal contenuto di quella che vale quel giorno (che finisce il giorno prima), con "
                     "solo le cose che cambiano sull'ingresso (\"orario: LUOGO HH:MM\", \"togli fermata\", \"aggiungi fermata dopo LUOGO\", \"sposta fermata\", "
                     "\"km\", \"giorni\", \"linea\"...). I giorni prima della data non cambiano mai, e una versione che comincia dopo resta dov'e'. Senza \"al\" "
                     "tiene la fine di prima. Dice i giorni che restano scoperti." + seguono + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della correzione");
        p.push_back(corsa());
        p.push_back(versione("La versione da correggere (contenuto, \"dal\" e \"al\"). Senza, si correggono il nome e i codici della corsa."));
        c.push_back({"correggi-corsa-linea",
                     "Corregge una versione di una corsa di linea scritta male, senza farne un'altra e con lo stesso codice della corsa, anche nei giorni gia' "
                     "passati (l'uscita dice quali cambiano); la correzione resta scritta con la data, il riferimento e l'utente. Mai sopra un'altra versione. "
                     "Se il pacchetto avrebbe un errore nuovo nei dati si ferma e lo dice; un errore nuovo sugli orari di lavoro lo dice e basta." + seguono + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della correzione");
        p.push_back(linea(true, "La linea (codice, es. LN-000001)."));
        c.push_back({"correggi-linea",
                     "Corregge una linea: il nome, i codici del committente (\"codice esterno: ...\", o \"nessuno\") e il lotto (\"lotto: CODICE\" o \"nessuno\"). "
                     "Il contratto non si cambia: si toglie la linea e si rifa'. La correzione resta scritta." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della fine");
        DefinizioneParametro l;
        l.nome = "--linee";
        l.tipo = TipoParametro::Valore;
        l.forma = FormaValore::Testo;
        l.incompatibili = {"--lotto"};
        l.descrizione = "Una o piu' linee, separate da \";\" (es. \"LN-000001;LN-000002\").";
        l.applica = [](Parametri& par, const std::string& v) { par.linee = v; };
        p.push_back(l);
        DefinizioneParametro lo = lotto(false, "Tutte le linee del lotto.");
        lo.incompatibili = {"--linee"};
        p.push_back(lo);
        DefinizioneParametro d = parametro_data_valore("--dal", false, "Il primo giorno in cui le linee non si fanno piu'.",
                                                       [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
        d.incompatibili = {"--togli"};
        p.push_back(d);
        DefinizioneParametro x = parametro_codice("--decisa-da", "Chi ha deciso la fine: committente o azienda (qui e' solo scritto).", false,
                                                  [](Parametri& par, const std::string& v) { par.decisa_da = v; });
        x.incompatibili = {"--togli"};
        p.push_back(x);
        p.push_back(togli("Annulla la fine: le corse riprendono la fine che avevano, se nessuno l'ha cambiata dopo.", {"--dal", "--decisa-da"}));
        c.push_back({"fine-linee",
                     "Scrive la fine di una linea, di piu' linee o di un lotto intero, da un giorno (--dal) e decisa da qualcuno (--decisa-da). La versione di corsa "
                     "che attraversa quel giorno finisce il giorno prima. Si rifiuta, con l'elenco, se una corsa da quel giorno fa anche una linea che non finisce, "
                     "o se una versione comincia da quel giorno in poi: mai tagliare fermate da solo. Dopo la fine nessun comando aggiunge o allunga una versione "
                     "di quella linea. Con --togli la annulla." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del togliere");
        p.push_back(linea(true, "La linea (codice, es. LN-000001)."));
        c.push_back({"togli-linea",
                     "Toglie una linea scritta per errore, con le sue corse (per una linea persa c'e' kzero fine-linee). Si rifiuta se una versione di corsa la fa insieme "
                     "a un'altra linea, o se un suo elemento e' usato da altro (un turno, un blocco, il modo delle corse, un calendario). Il codice non si da' piu'." +
                         anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del togliere");
        p.push_back(corsa());
        p.push_back(versione("La versione da togliere: quella che aveva accorciato riprende la sua fine. Senza, tutta la corsa, con i suoi cambi temporanei."));
        p.push_back(righe_dei_turni());
        c.push_back({"togli-corsa-linea",
                     "Toglie una versione di una corsa di linea, o tutta la corsa, scritta per errore. La versione accorciata riprende la sua fine, se nessuno l'ha "
                     "cambiata dopo, mai oltre la fine di una linea e mai sopra un'altra versione. Con --versione si rifiuta se la versione ha delle deviazioni e, se e' l'unica, "
                     "anche se la corsa ha interruzioni o date aggiunte: prima si tolgono, oppure si toglie la corsa intera (senza --versione). Si rifiuta se un suo elemento e' "
                     "usato da altro (con --versione la corsa se ne va anche dai turni)." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del lotto");
        p.push_back(lotto(true, "Il lotto (il codice lo sceglie l'utente; lo stesso del gruppo in gruppi_servizi.json, se c'e' gia')."));
        DefinizioneParametro x = contratto(false, "Per un lotto nuovo, obbligatorio: il suo contratto (poi non si cambia).");
        x.incompatibili = {"--togli"};
        p.push_back(x);
        p.push_back(togli("Toglie il lotto dal registro, se non ha linee; un gruppo di servizi con altri servizi resta com'e'.", {"--contratto"}));
        c.push_back({"lotto-linee",
                     "Scrive un lotto (linee affidate insieme): nuovo, con --contratto; copiato, se il codice c'e' gia' in gruppi_servizi.json; oppure ne corregge il nome "
                     "e la nota, anche nel gruppo di servizi (\"nome: ...\", \"nota: ...\" sull'ingresso)." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    // --- I cambi temporanei di una corsa (K-046) ---
    const auto deviazione = [] {
        return parametro_codice("--deviazione", "Il numero della deviazione (kzero linee lo dice).", true, [](Parametri& par, const std::string& v) {
            const bool cifre = !v.empty() && v.size() <= 5 && std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
            par.deviazione = cifre ? std::stoi(v) : -1;
            if (par.deviazione == 0) par.deviazione = -1;
        });
    };
    const auto dal = [](std::string descrizione) {
        return parametro_data_valore("--dal", true, std::move(descrizione), [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    const auto al = [](std::string descrizione, std::vector<std::string> incompatibili) {
        DefinizioneParametro x = parametro_data_valore("--al", false, std::move(descrizione), [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); });
        x.incompatibili = std::move(incompatibili);
        return x;
    };
    const auto riapri = [](std::string descrizione) {
        DefinizioneParametro x;
        x.nome = "--riapri";
        x.tipo = TipoParametro::Interruttore;
        x.incompatibili = {"--al"};
        x.descrizione = std::move(descrizione);
        x.applica = [](Parametri& par, const std::string&) { par.riapri = true; };
        return x;
    };
    const auto elenco = [](const char* nome, std::string descrizione, std::vector<std::string> incompatibili, bool obbligatorio, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro x;
        x.nome = nome;
        x.tipo = TipoParametro::Valore;
        x.forma = FormaValore::Testo;
        x.obbligatorio = obbligatorio;
        x.incompatibili = std::move(incompatibili);
        x.descrizione = std::move(descrizione);
        x.applica = applica;
        return x;
    };
    // Le corse di un'interruzione: una o piu' corse, tutte quelle di una o piu' linee, o di un lotto.
    const auto gruppo = [&](std::vector<DefinizioneParametro>& p) {
        p.push_back(elenco("--corse", "Una o piu' corse di linea, separate da \";\" (es. \"CL-000001;CL-000002\"). Serve uno solo tra --corse, --linee e --lotto.", {"--linee", "--lotto"}, false,
                           [](Parametri& par, const std::string& v) { par.corse = v; }));
        p.push_back(elenco("--linee", "Tutte le corse di una o piu' linee, separate da \";\" (es. \"LN-000001;LN-000002\").", {"--corse", "--lotto"}, false,
                           [](Parametri& par, const std::string& v) { par.linee = v; }));
        DefinizioneParametro l = lotto(false, "Tutte le corse delle linee del lotto.");
        l.incompatibili = {"--corse", "--linee"};
        p.push_back(l);
    };
    const std::string gruppo_testo = " Con --linee o --lotto si rifiuta, con l'elenco, se una corsa di quei giorni fa anche una linea che non e' tra quelle: si indicano le corse. O tutte o nessuna.";
    {
        auto p = scrittura("della deviazione");
        p.push_back(corsa());
        p.push_back(dal("Il primo giorno della deviazione: decide la versione, quella che vale quel giorno."));
        p.push_back(al("L'ultimo giorno. Senza, la deviazione e' aperta: vale fino alla fine della versione.", {}));
        c.push_back({"nuova-deviazione",
                     "Scrive una deviazione: un cambio temporaneo del percorso o degli orari di una corsa di linea (lavori, una strada chiusa, il mercato). Parte dal contenuto della "
                     "versione, con le stesse righe a pezzi di kzero cambia-corsa-linea sull'ingresso (\"togli fermata\", \"aggiungi fermata dopo LUOGO\", \"orario: LUOGO HH:MM\", "
                     "\"km\"...), piu' \"motivo: ...\" e, se vale solo in alcuni giorni, \"giorni: giovedi\". La versione non si taglia e il codice della sua corsa non cambia: nasce una "
                     "corsa in piu' (C-CL-000001-D1). Le linee e il calendario di base sono sempre quelli della versione." + seguono + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della correzione");
        p.push_back(corsa());
        p.push_back(deviazione());
        c.push_back({"correggi-deviazione",
                     "Corregge una deviazione scritta male, con lo stesso codice della corsa: \"dal\", \"al\" (o \"al: aperta\"), \"giorni\" (o \"giorni: della versione\"), \"motivo\" e le righe "
                     "del contenuto. La correzione resta scritta con la data, il riferimento e l'utente. Se il pacchetto avrebbe un errore nuovo nei dati si ferma e lo dice." + seguono + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della chiusura");
        p.push_back(corsa());
        p.push_back(deviazione());
        p.push_back(al("L'ultimo giorno di una deviazione aperta.", {"--riapri"}));
        p.push_back(riapri("Toglie la fine: la deviazione torna aperta."));
        p.push_back(righe_dei_turni());
        c.push_back({"chiudi-deviazione", "Scrive l'ultimo giorno di una deviazione aperta (--al), o la riapre (--riapri). Dal giorno dopo la corsa torna da sola al percorso della versione, e i turni con lei." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del togliere");
        p.push_back(corsa());
        p.push_back(deviazione());
        p.push_back(righe_dei_turni());
        c.push_back({"togli-deviazione",
                     "Toglie una deviazione scritta per errore (una finita si lascia: dice com'era). La sua corsa se ne va anche dai turni, che tornano a quella di sempre. Si rifiuta se e' usata da un blocco o dal modo delle corse. Il numero "
                     "non si da' piu'." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("dell'interruzione");
        gruppo(p);
        p.push_back(dal("Il primo giorno in cui le corse non si fanno."));
        p.push_back(al("L'ultimo giorno. Senza, l'interruzione e' aperta: resta finche' non la si chiude.", {}));
        DefinizioneParametro x = parametro_codice("--decisa-da", "Chi l'ha deciso: committente, azienda o causa_esterna (la neve, uno sciopero).", true,
                                                  [](Parametri& par, const std::string& v) { par.decisa_da = v; });
        p.push_back(x);
        c.push_back({"interrompi-corse",
                     "Scrive un'interruzione: i giorni in cui una o piu' corse di linea non si fanno (neve, sciopero, strada impraticabile), con \"motivo: ...\" e la conferma sull'ingresso: \"confermata "
                     "da: mail del committente\" e \"confermata il: AAAA-MM-GG HH:MM\" (senza, si rifiuta: la corsa si fa; se potrebbe non farsi: kzero nuovo-preavviso). Facoltative: \"come si vede: "
                     "resta|tolta\", \"orario autista: solito|dopo\", \"senza corse: viene|non viene\". Nei turni la corsa annullata resta, e si vede. Vale per tutte le "
                     "versioni e le deviazioni, anche per quelle scritte dopo. Le corse del gruppo che in quei giorni non girano, o sono gia' ferme, si saltano e si dicono; si rifiuta sopra una "
                     "data aggiunta o sopra un'altra interruzione." + gruppo_testo + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della correzione");
        gruppo(p);
        p.push_back(dal("Il primo giorno dell'interruzione da correggere: la riconosce."));
        c.push_back({"correggi-interruzione",
                     "Corregge le interruzioni che cominciano quel giorno: \"dal\", \"al\" (o \"al: aperta\"), \"decisa da\", \"motivo\", la conferma, \"come si vede\", \"orario "
                     "autista\", \"senza corse\" (\"dell'azienda\" toglie la scelta) sull'ingresso. Annullare altri giorni vuole una conferma nuova; ridarne alla corsa no. Se quelle del gruppo non sono tutte uguali si "
                     "rifiuta, con l'elenco." + gruppo_testo + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("della chiusura");
        gruppo(p);
        p.push_back(dal("Il primo giorno dell'interruzione: la riconosce."));
        p.push_back(al("L'ultimo giorno di un'interruzione aperta.", {"--riapri"}));
        p.push_back(riapri("Toglie la fine: l'interruzione torna aperta."));
        c.push_back({"chiudi-interruzione", "Scrive l'ultimo giorno delle interruzioni aperte che cominciano quel giorno (--al), o le riapre (--riapri, con una conferma nuova "
                     "sull'ingresso). I giorni liberi tornano subito; un giorno in cui il posto della corsa e' occupato resta fermo, da riorganizzare, e il comando dice i passi (un giorno prima di --data resta annullato com'era)." + gruppo_testo + anteprima, cartella, p, uscita,
                     esegui_linea});
    }
    {
        auto p = scrittura("del togliere");
        gruppo(p);
        p.push_back(dal("Il primo giorno dell'interruzione da togliere: la riconosce."));
        c.push_back({"togli-interruzione", "Toglie le interruzioni che cominciano quel giorno: le corse si fanno di nuovo. Non chiede niente. I giorni liberi tornano subito; un giorno in "
                     "cui il posto della corsa e' occupato resta fermo, da riorganizzare, e il comando dice chi lo tiene e i passi (un giorno prima di --data resta annullato com'era)." + gruppo_testo + anteprima, cartella, p, uscita,
                     esegui_linea});
    }
    const auto date = [&] {
        return elenco("--date", "Uno o piu' giorni AAAA-MM-GG, separati da \";\" (es. \"2026-12-13;2026-12-20\").", {}, true, [](Parametri& par, const std::string& v) { par.date = v; });
    };
    {
        auto p = scrittura("delle date");
        p.push_back(corsa());
        p.push_back(date());
        c.push_back({"aggiungi-date-corsa",
                     "Fa girare una corsa di linea in uno o piu' giorni che non sarebbero suoi (la fiera di domenica), con \"motivo: ...\" sull'ingresso. Dice con quale contenuto gira: la "
                     "deviazione che prende quel giorno, se c'e', se no la versione. Si rifiuta se quel giorno la corsa gira gia', non ha nessuna versione o c'e' un'interruzione." + anteprima,
                     cartella, p, uscita, esegui_linea});
    }
    {
        auto p = scrittura("del togliere");
        p.push_back(corsa());
        p.push_back(date());
        c.push_back({"togli-date-corsa", "Toglie una o piu' date aggiunte. Si rifiuta se una deviazione resterebbe senza nessun giorno in cui la corsa gira." + anteprima, cartella, p, uscita, esegui_linea});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(contratto(false, "Solo le linee di questo contratto."));
        p.push_back(lotto(false, "Solo le linee di questo lotto."));
        p.push_back(linea(false, "Solo questa linea."));
        c.push_back({"linee",
                     "L'elenco delle linee, lotto per lotto: il contratto, lo stato (senza corse; gira o non gira nel periodo del pacchetto; da quando finisce e chi "
                     "l'ha deciso) e ogni versione delle sue corse con il periodo, i giorni, la prima e l'ultima fermata con l'ora, il pezzo della linea e i km come li "
                     "ha scritti il committente (o \"non scritti\"). Sotto ogni versione le sue deviazioni; sotto la corsa le interruzioni (chi l'ha deciso, quante "
                     "giornate) e le date aggiunte; dice quali sono aperte e fin dove valgono adesso. Le giornate sono quelle in cui la corsa gira davvero, con a parte "
                     "quelle interrotte. Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"elenco_linee", 3}, esegui_linee});
    }
    return c;
}

// --- Schede persona (K-031) --------------------------------------------------------------------------------------------

std::vector<DefinizioneComando> comandi_persone() {
    std::vector<DefinizioneComando> c;
    const std::vector<DefinizioneArgomento> cartella = {{"cartella", "Cartella del pacchetto (chiuso, livello completo, per scrivere)."}};
    const Schema uscita{"scheda_persona", 8};
    const auto testo = [](const char* nome, bool obbligatorio, std::string descrizione, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro x;
        x.nome = nome;
        x.tipo = TipoParametro::Valore;
        x.forma = FormaValore::Testo;
        x.obbligatorio = obbligatorio;
        x.descrizione = std::move(descrizione);
        x.applica = applica;
        return x;
    };
    const auto interruttore = [](const char* nome, std::string descrizione, void (*applica)(Parametri&, const std::string&)) {
        DefinizioneParametro t;
        t.nome = nome;
        t.tipo = TipoParametro::Interruttore;
        t.descrizione = std::move(descrizione);
        t.applica = applica;
        return t;
    };
    const auto scheda = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--scheda", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.scheda = v; });
    };
    const auto persona = [](bool obbligatorio, std::string descrizione) {
        return parametro_codice("--persona", std::move(descrizione), obbligatorio, [](Parametri& par, const std::string& v) { par.persona = v; });
    };
    const auto dal = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--dal", obbligatorio, std::move(descrizione),
                                     [](Parametri& par, const std::string& v) { par.dal = kzero::day_from_text(v); });
    };
    const auto al = [](bool obbligatorio, std::string descrizione) {
        return parametro_data_valore("--al", obbligatorio, std::move(descrizione),
                                     [](Parametri& par, const std::string& v) { par.al = kzero::day_from_text(v); });
    };
    const auto base_scrittura = [](const std::string& di_che) {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa dell'argomento: con --scrivi si scrive nella "
                                                  "cassaforte; senza, si vede soltanto (anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        DefinizioneParametro r;
        r.nome = "--riferimento";
        r.tipo = TipoParametro::Valore;
        r.forma = FormaValore::Testo;
        r.obbligatorio = true;
        r.descrizione = "Il riferimento " + di_che + " (es. la mail, la telefonata, la riunione). Dato comune: senza nomi di persone.";
        r.applica = [](Parametri& par, const std::string& v) { par.riferimento = v; };
        p.push_back(r);
        p.push_back(parametro_data_valore("--data", true, "La data scritta da chi lo scrive (il programma non usa l'orologio).",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        return p;
    };
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(true),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro s = parametro_scrivi("La cartella del pacchetto chiuso, la stessa del secondo argomento: con --scrivi le "
                                                  "schede si scrivono nel pacchetto e nella cassaforte; senza, si vedono soltanto "
                                                  "(anteprima).");
        s.obbligatorio = false;
        p.push_back(s);
        p.push_back(parametro_codice("--profilo", "Il profilo delle schede persona (codice di profili_schede_persona.json).", true,
                                     [](Parametri& par, const std::string& v) { par.profilo = v; }));
        p.push_back(parametro_codice("--contratto", "Il contratto delle schede (contratti.json), del committente del profilo: la nostra ditta e' "
                                                    "la sua azienda.",
                                     true, [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(parametro_data_valore("--data", true,
                                          "La presa in carico, scritta dall'utente (il programma non usa l'orologio): una scheda con il Dal da questo "
                                          "giorno in poi vale dal Dal; prima, serve una scelta (--validita).",
                                          [](Parametri& par, const std::string& v) { par.data_sblocco = kzero::day_from_text(v); }));
        p.push_back(testo("--riferimento", true, "Il riferimento delle schede (es. la mail del committente). Dato comune: senza nomi di persone.",
                          [](Parametri& par, const std::string& v) { par.riferimento = v; }));
        p.push_back(testo("--validita", false,
                          "Da quando valgono le schede del file con il Dal prima della presa in carico: attivazione (il Dal), presa-in-carico "
                          "oppure una data AAAA-MM-GG. Senza, quelle schede si fermano: il programma non sceglie.",
                          [](Parametri& par, const std::string& v) { par.validita = v; }));
        p.push_back(testo("--validita-scheda", false,
                          "La scelta per una o piu' schede, che vince su --validita: Numero=valore, separate da \";\" (es. \"1002=2026-11-20\"). Un "
                          "Numero che non e' nel file e' un errore (niente letto); per una scheda uguale all'ultima versione la scelta non serve, e "
                          "l'uscita lo dice.",
                          [](Parametri& par, const std::string& v) { par.validita_schede = v; }));
        p.push_back(testo("--stessa-persona", false,
                          "Le schede nuove della stessa persona, deciso da chi legge (il programma non unisce mai per nome): Numero=Numero (un'altra "
                          "riga del file o una scheda del pacchetto) oppure Numero=PT-000001 (una persona che c'e' gia'), separate da \";\" "
                          "(es. \"1002=1001;1003=PT-000004\"). Senza, ogni scheda nuova fa nascere una persona nuova (con l'avviso \"stessa "
                          "persona?\" se il nome e' uguale o simile).",
                          [](Parametri& par, const std::string& v) { par.stessa_persona = v; }));
        c.push_back({"leggi-schede-persona",
                     "Legge le schede persona del committente (la domanda di trasporto di una persona, una riga per scheda e verso) da un file "
                     "Excel (.xlsx) con il profilo: caselle unite comprese, le Note mai. La scheda si riconosce dal committente, dal Numero e "
                     "dall'anno: lo stesso Numero gia' nel pacchetto = versione nuova dalla data scelta (i giorni prima non cambiano mai); una "
                     "scheda uguale all'ultima versione non fa niente; una scheda che non torna si ferma, le altre vanno avanti; un file con "
                     "poche schede non toglie le altre. Per ogni viaggio dice chi lo fa (la regola del profilo sulle ditte scritte). Una "
                     "scheda nuova fa nascere una persona nuova, a meno di --stessa-persona. Senza --scrivi mostra soltanto cosa cambierebbe "
                     "(scrive solo la voce del registro). Serve chi ha i dati personali e particolari. Del file si tiene solo l'impronta.",
                     {{"file", "Il file Excel (.xlsx) del committente, che non si modifica mai."}, {"cartella", "Cartella del pacchetto chiuso."}},
                     p, Schema{"lettura_schede_persona", 2}, esegui_leggi_schede_persona});
    }
    {
        auto p = base_scrittura("della scheda nuova");
        p.push_back(parametro_codice("--contratto", "Il contratto della scheda (contratti.json): il committente e la nostra ditta vengono da li'.", true,
                                     [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(persona(false, "La persona della scheda, se c'e' gia' (PT-000001); senza, la riga \"nome: ...\" fa nascere una persona nuova."));
        p.push_back(dal(false, "Da quando vale in K-Zero, dentro il periodo della scheda (senza: dal suo \"dal\")."));
        c.push_back({"nuova-scheda-persona",
                     "Scrive a mano una scheda persona nuova (versione 1), con i valori sull'ingresso standard, una riga per valore: dal, al, "
                     "partenza e arrivo (casa o il codice di un luogo), l'indirizzo della casa (via, via2, citta, valle), i giorni con l'ora "
                     "(\"lunedi: 08:30\": l'arrivo all'andata, la partenza al ritorno), ditte, fa, rinnovo, attrezzato, accompagnatore, "
                     "accompagnatore di, tipo, numero, anno, nome. Il verso viene dai lati (la casa nella partenza: andata). I codici (SP-000001, "
                     "PT-000001) li da' il programma. Serve chi ha i dati personali e particolari; senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della modifica");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        p.push_back(dal(true, "Da quando vale la versione nuova (i giorni prima non cambiano mai)."));
        c.push_back({"cambia-scheda-persona",
                     "Cambia a mano una scheda persona: una versione nuova dal giorno --dal, copia di quella che vale quel giorno con i valori "
                     "dell'ingresso standard (gli stessi di kzero nuova-scheda-persona, tranne nome, numero e anno; \"lunedi: no\" toglie un "
                     "giorno). Il verso non si cambia (l'altro verso e' un'altra scheda). Le versioni che cominciavano da --dal in poi si "
                     "tolgono; una lettura del file dopo la modifica a mano la lascia, con un avviso, se il file non e' cambiato. Senza --scrivi "
                     "mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("del togliere");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        p.push_back(interruttore("--tutte", "Toglie tutte le versioni (senza: solo l'ultima, e quella di prima riprende la sua fine).",
                                 [](Parametri& par, const std::string&) { par.tutte = true; }));
        c.push_back({"togli-scheda-persona",
                     "Toglie una scheda persona scritta per errore: l'ultima versione (quella di prima riprende la sua fine) o, con --tutte, tutta la "
                     "scheda e le sue sospensioni. Il codice non si da' piu'; restano scritti il riferimento e la data. Una lettura del file che ne "
                     "ha poche non toglie mai niente: togliere e' solo a mano. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della decisione");
        p.push_back(persona(true, "La persona che si unisce all'altra (PT-000001)."));
        p.push_back(parametro_codice("--come", "La persona che resta (PT-000002).", true, [](Parametri& par, const std::string& v) { par.come = v; }));
        p.push_back(interruttore("--no", "Sono persone diverse: l'avviso \"stessa persona?\" non torna per loro.",
                                 [](Parametri& par, const std::string&) { par.no = true; }));
        c.push_back({"stessa-persona",
                     "Decide a mano se due persone sono la stessa (le schede di --persona passano a --come, e --persona resta unita a --come: il "
                     "codice non torna mai) o, con --no, persone diverse. Il programma non unisce mai per nome: lo stesso nome o un nome simile "
                     "sono solo avvisi (K-CTR-210). Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della modifica");
        p.push_back(persona(true, "La persona (PT-000001)."));
        c.push_back({"cambia-persona",
                     "Cambia il nome di una persona, con la riga \"nome: Cognome, Nome\" sull'ingresso standard (mai come argomento). La casa sta "
                     "nelle schede (kzero cambia-scheda-persona). Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della scelta");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        p.push_back(dal(true, "Da quando vale la scelta (i giorni prima non cambiano; con --togli: la scelta da togliere)."));
        p.push_back(interruttore("--togli", "Toglie le scelte sull'orario che cominciano da --dal: valgono di nuovo quelle di prima.",
                                 [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"orario-persona",
                     "Scrive l'orario della ditta per giorno della settimana, da --dal: \"lunedi: confermato\" (l'orario del committente va bene), "
                     "\"martedi: 08:10\" (cambiato: l'orario della ditta), \"tutti: provvisorio\". Ogni scelta ricorda l'orario del committente di "
                     "quel momento: se il committente lo cambia, un avviso lo dice (K-CTR-209); una lettura nuova non cancella mai le scelte. "
                     "L'orario della ditta (confermato o cambiato) deve stare nella finestra del centro o della scuola in ogni viaggio, da --dal "
                     "finche' vale la scelta (K-032): mai fuori dall'orario del centro; fuori dalla regola o dal bordo della ditta solo con una "
                     "deroga della scheda (kzero deroga-persona). Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della scelta");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        p.push_back(dal(true, "Da quando vale la scelta (i giorni prima non cambiano; con --togli: la scelta da togliere)."));
        p.push_back(interruttore("--togli", "Toglie le scelte su chi fa il viaggio che cominciano da --dal: vale di nuovo quella di prima.",
                                 [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"chi-fa-viaggio",
                     "Scrive a mano chi fa il viaggio di un giorno della settimana, da --dal: \"lunedi: nostra\", \"martedi: ditta AZ-0002\" (un'"
                     "azienda del pacchetto), \"mercoledi: altra Nome della ditta\", \"tutti: da decidere\". Vince sulla regola del profilo; se il "
                     "committente cambia le ditte dopo la scelta, un avviso lo dice (K-CTR-209). Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della sospensione");
        DefinizioneParametro s = scheda(false, "La scheda persona da sospendere (SP-000001).");
        s.incompatibili = {"--persona", "--luogo"};
        p.push_back(s);
        DefinizioneParametro pe = persona(false, "La persona da sospendere, tutte le sue schede (PT-000001).");
        pe.incompatibili = {"--scheda", "--luogo"};
        p.push_back(pe);
        DefinizioneParametro lu = parametro_codice("--luogo", "Il luogo chiuso (luoghi.json): tutte le schede con quel luogo.", false,
                                                   [](Parametri& par, const std::string& v) { par.luogo = v; });
        lu.incompatibili = {"--scheda", "--persona"};
        p.push_back(lu);
        p.push_back(dal(true, "Il primo giorno della sospensione (con --togli: la sospensione da togliere)."));
        p.push_back(al(false, "L'ultimo giorno della sospensione (incluso)."));
        p.push_back(interruttore("--togli", "Toglie la sospensione che comincia da --dal.", [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"sospendi-schede-persona",
                     "Sospende a mano una scheda, tutte le schede di una persona o tutte le schede con un luogo (es. il centro chiuso), dal --dal "
                     "all'--al, con il motivo sull'ingresso standard (\"motivo: chiusura\", assenza o altro). La scheda resta com'e'; quei giorni "
                     "il viaggio non si fa. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("dell'eccezione");
        p.push_back(persona(true, "La persona (PT-000001)."));
        p.push_back(dal(true, "Il primo giorno dell'eccezione (con --togli: l'eccezione da togliere)."));
        DefinizioneParametro a = al(false, "L'ultimo giorno dell'eccezione (incluso): fuori dal periodo la consegna torna a un responsabile.");
        a.incompatibili = {"--fino-al", "--togli"};
        p.push_back(a);
        DefinizioneParametro to = interruttore("--togli", "Toglie l'eccezione che comincia da --dal (sull'ingresso il verso e, se dal --dal ce n'e' "
                                                          "piu' d'una, il luogo).",
                                               [](Parametri& par, const std::string&) { par.togli = true; });
        to.incompatibili = {"--al", "--fino-al"};
        p.push_back(to);
        DefinizioneParametro fa = parametro_data_valore("--fino-al", false,
                                                        "Accorcia l'eccezione che comincia da --dal (K-033, la revoca dell'autonomia): l'ultimo giorno in "
                                                        "cui vale, prima della sua fine; i giorni prima non cambiano. Si accorcia soltanto: mai prima del "
                                                        "--dal (per quello, --togli), mai oltre la fine.",
                                                        [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); });
        fa.incompatibili = {"--al", "--togli"};
        p.push_back(fa);
        c.push_back({"consegna-persona",
                     "Scrive un'eccezione alla consegna di base (a un responsabile): la persona puo' scendere senza un responsabile, a casa o in un "
                     "luogo, dal --dal all'--al. Sull'ingresso standard, tutte obbligatorie: \"verso: ritorno\", \"luogo: casa\" (o il codice di un "
                     "luogo), \"documento: ...\" (il riferimento del documento), \"autorizzata da: ...\"; dal K-033 anche \"giorni: lunedi, venerdi\" "
                     "(senza: tutti). Vale solo dove la persona scende quel giorno: al ritorno nel punto fuori casa del giorno o, senza punto, a casa (una "
                     "eccezione \"a casa\" finisce con un cambio di casa). Due eccezioni della stessa persona e verso si sovrappongono solo nello "
                     "stesso luogo e in un giorno in comune. --fino-al la accorcia. Dato particolare. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della deroga");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        p.push_back(dal(true, "Il primo giorno della deroga (con --togli: la deroga da togliere)."));
        p.push_back(al(false, "L'ultimo giorno della deroga (incluso): fuori dal periodo vale di nuovo la regola."));
        p.push_back(interruttore("--togli", "Toglie la deroga della scheda che comincia da --dal (sull'ingresso niente).",
                                 [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"deroga-persona",
                     "Scrive una deroga alla finestra oraria del centro (K-032) per una scheda persona, dal --dal all'--al: nei giorni della "
                     "settimana scritti l'orario della ditta puo' stare fuori dalla regola (o dal bordo della ditta) dentro la finestra della "
                     "deroga, mai fuori dall'orario del centro. Sull'ingresso standard, tutte obbligatorie: \"giorni: lunedi, mercoledi\" (o "
                     "\"tutti\"), \"dalle: 09:30\", \"alle: 09:45\", \"motivo: ...\", \"autorizzata da: ...\". Dato particolare. Una deroga che non "
                     "serve in nessun giorno non si scrive. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {   // K-037: il visto sull'ora
        auto p = base_scrittura("del visto");
        p.push_back(scheda(true, "La scheda persona (codice, es. SP-000001)."));
        DefinizioneParametro g;
        g.nome = "--giorno";
        g.tipo = TipoParametro::Scelta;
        g.valori = {"domenica", "giovedi", "lunedi", "martedi", "mercoledi", "sabato", "venerdi"};
        g.obbligatorio = true;
        g.descrizione = "Il giorno della settimana del visto (un visto vale per un giorno della settimana).";
        g.applica = [](Parametri& par, const std::string& v) { par.giorno = v; };
        p.push_back(g);
        p.push_back(dal(true, "Da quando vale il visto: le ore vengono dal primo giorno di quel giorno della settimana, da qui in poi, in cui "
                              "il legame vale (con --togli: il visto da togliere)."));
        p.push_back(interruttore("--togli", "Toglie il visto della scheda con quel giorno e quel --dal, e il suo motivo (anche dalla cassaforte); "
                                            "sull'ingresso niente. Torna a valere il visto di prima, se non era gia' finito.",
                                 [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"orario-visto",
                     "Scrive il visto sull'ora (K-037): una persona ha guardato la differenza tra l'ora della scheda servizio del legame e l'orario "
                     "della ditta (avviso K-CTR-245) per un giorno della settimana, e va bene cosi'. Il visto spegne soltanto K-CTR-245 e finisce al "
                     "primo cambio (la scheda servizio, il passaggio, l'ora della scheda o l'orario della ditta), anche se poi i valori tornano. Le "
                     "ore le prende il programma dal primo giorno valido da --dal. Sull'ingresso standard, obbligatoria: \"motivo: ...\" (dato "
                     "particolare). Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    // K-033: la casa e il punto della persona.
    {
        auto p = base_scrittura("della casa");
        p.push_back(persona(true, "La persona (PT-000001)."));
        p.push_back(dal(true, "Da quando vale la casa (i giorni prima non cambiano mai; le voci con un dal uguale o dopo sono sostituite)."));
        c.push_back({"casa-persona",
                     "Scrive la casa di una persona da --dal: \"casa: CODICE\" (una casa porta a porta del pacchetto, o un codice nuovo con le righe "
                     "dell'indirizzo: via, civico, frazione, comune, cap, coordinate, nome, nota) oppure \"casa: nessuna\", sull'ingresso standard. "
                     "Un trasloco e' una casa nuova da un giorno: i giorni prima non cambiano. Il codice nuovo e' un dato comune: mai una parola del "
                     "nome della persona o dell'indirizzo. Con le persone unite vale anche per loro (\"anche per\"). L'indirizzo e' un dato personale "
                     "legato. Senza --scrivi mostra soltanto cosa cambierebbe (e la casa giorno per giorno).",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della correzione");
        p.push_back(parametro_codice("--casa", "La casa (luogo privato porta a porta di luoghi.json).", true,
                                     [](Parametri& par, const std::string& v) { par.casa = v; }));
        c.push_back({"indirizzo-casa",
                     "Corregge l'indirizzo di una casa porta a porta, a pezzi: le righe sull'ingresso standard (via, civico, frazione, comune, cap, "
                     "coordinate, nome, nota; \"indirizzo:\" e' il vecchio testo solo, che non va con via o civico); una riga con il valore vuoto toglie "
                     "il campo. Vale per tutti i giorni (per un trasloco, kzero casa-persona). Resta scritto quali campi sono cambiati, mai i valori. "
                     "Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("del visto");
        p.push_back(scheda(true, "La scheda persona (SP-000001)."));
        p.push_back(parametro_codice("--versione", "La versione della scheda (senza: l'ultima).", false, [](Parametri& par, const std::string& v) {
            const bool cifre = !v.empty() && v.size() <= 5 && std::all_of(v.begin(), v.end(), [](char x) { return x >= '0' && x <= '9'; });
            par.versione = cifre ? std::stoi(v) : -1;
            if (par.versione == 0) par.versione = -1;
        }));
        p.push_back(interruttore("--togli", "Toglie il \"visto\" della versione: l'avviso torna.", [](Parametri& par, const std::string&) { par.togli = true; }));
        c.push_back({"indirizzo-visto",
                     "Segna \"visto, va bene\" sull'indirizzo che il file del committente scrive per una versione di una scheda, diverso da quello "
                     "della casa della persona (K-CTR-232): l'avviso non torna per quella versione e quella casa (torna con una versione nuova o "
                     "un'altra casa). Il programma non cambia mai la casa da solo. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("del punto");
        DefinizioneParametro pe = persona(false, "La persona (PT-000001), per un punto nuovo.");
        pe.incompatibili = {"--punto"};
        p.push_back(pe);
        DefinizioneParametro d = dal(false, "Il primo giorno del punto nuovo.");
        d.incompatibili = {"--punto"};
        p.push_back(d);
        DefinizioneParametro a = al(false, "L'ultimo giorno del punto nuovo (incluso): fuori dal periodo la persona sale o scende a casa.");
        a.incompatibili = {"--punto"};
        p.push_back(a);
        DefinizioneParametro pu = parametro_codice("--punto", "Un punto che c'e' (PU-000001): da solo completa il documento (\"documento:\" e "
                                                              "\"autorizzata da:\" sull'ingresso), con --togli lo toglie, con --fino-al lo accorcia.",
                                                   false, [](Parametri& par, const std::string& v) { par.punto = v; });
        pu.incompatibili = {"--al", "--dal", "--persona"};
        p.push_back(pu);
        DefinizioneParametro to = interruttore("--togli", "Toglie il punto --punto (non con un'eccezione alla consegna legata: prima quella).",
                                               [](Parametri& par, const std::string&) { par.togli = true; });
        to.incompatibili = {"--fino-al"};
        p.push_back(to);
        DefinizioneParametro fa = parametro_data_valore("--fino-al", false,
                                                        "Accorcia il punto --punto e l'eccezione alla consegna legata: l'ultimo giorno in cui valgono, "
                                                        "prima della fine; i giorni prima non cambiano. Si accorcia soltanto: mai prima del suo primo "
                                                        "giorno (per quello, --togli).",
                                                        [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); });
        fa.incompatibili = {"--togli"};
        p.push_back(fa);
        c.push_back({"punto-persona",
                     "Scrive un punto fuori casa: dove la persona sale (andata) o scende (ritorno) invece che a casa, dal --dal all'--al, in alcuni "
                     "giorni della settimana. Sull'ingresso standard: \"verso: andata\" (o ritorno), \"luogo: CODICE\" (una fermata, un altro luogo o "
                     "un codice nuovo con le righe dell'indirizzo: un luogo privato porta a porta), \"giorni: lunedi\" (senza: tutti), \"documento: "
                     "...\" e \"autorizzata da: ...\" (il documento della famiglia: per scendere serve sempre; per salire come dice il regolamento del "
                     "contratto, salita_fuori_casa: \"obbligatorio\" lo vuole prima, \"consigliato\" da' un avviso), \"consegna: nessuno\" (solo al "
                     "ritorno: scrive anche l'eccezione alla consegna legata). Con --punto completa il documento, toglie (--togli) o accorcia "
                     "(--fino-al). Il codice (PU-000001) lo da' il programma. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    // K-034: il legame persona -> scheda servizio (comune: solo codici). K-Zero propone, una persona conferma.
    {
        auto p = base_scrittura("del legame");
        p.push_back(scheda(true, "La scheda persona (SP-000001)."));
        DefinizioneParametro d = dal(false, "Il primo giorno della voce nuova (con --togli: il primo giorno della voce da togliere). I giorni prima non "
                                            "cambiano mai.");
        d.incompatibili = {"--fino-al"};
        p.push_back(d);
        DefinizioneParametro to = interruttore("--togli", "Toglie la voce che comincia il --dal (scritta per errore): resta scritta, segnata \"tolta\", "
                                                          "e non conta piu'; non si ripristina (si scrive una voce nuova).",
                                               [](Parametri& par, const std::string&) { par.togli = true; });
        to.incompatibili = {"--fino-al"};
        p.push_back(to);
        DefinizioneParametro fa = parametro_data_valore("--fino-al", false,
                                                        "Accorcia la voce in vigore quel giorno: l'ultimo giorno in cui vale, prima della sua fine; dal "
                                                        "giorno dopo nessun legame (fino alla voce dopo, se c'e'). Si accorcia soltanto.",
                                                        [](Parametri& par, const std::string& v) { par.fino_al = kzero::day_from_text(v); });
        fa.incompatibili = {"--togli", "--dal"};
        p.push_back(fa);
        c.push_back({"lega-persona",
                     "Scrive a mano il legame di una scheda persona: su quale scheda servizio (del committente, con il codice o l'ID, o della ditta) "
                     "viaggia la persona, dove sale e dove scende (luogo e volta), dal --dal. Sull'ingresso standard una riga per regola, \"regola: "
                     "<scheda> / <luogo dove sale> [/ volta] -> <luogo dove scende> [/ volta] [/ lunedi, martedi]\" (la volta serve se il luogo c'e' piu' "
                     "volte; senza giorni: tutti), oppure \"nessuno\" (da quel giorno nessun legame). Una voce dal giorno D chiude quella di prima a D-1, "
                     "le voci da D in poi restano scritte, sostituite. Rifiuta una regola senza nessun giorno valido (altro committente o azienda, "
                     "passaggi che non ci sono o al contrario, un luogo che non e' quello della persona ne' un punto di trasbordo autorizzato...). Con "
                     "--togli toglie la voce del --dal, con --fino-al la accorcia. Senza --scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        auto p = base_scrittura("della conferma");
        p.push_back(dal(true, "Il --dal della proposta: il primo giorno dei legami confermati."));
        c.push_back({"conferma-legami",
                     "Conferma le righe pronte di kzero proponi-legami (sull'ingresso standard, una per riga: \"SP-000001: <scheda> / <luogo> / <volta> "
                     "-> <luogo> / <volta> [/ giorni]\"): ogni riga dev'essere ancora un candidato il --dal, se no niente e' scritto. Una voce per "
                     "scheda persona dal --dal (le voci da quel giorno in poi restano scritte, sostituite). Nessuna conferma \"di tutto\". Senza "
                     "--scrivi mostra soltanto cosa cambierebbe.",
                     cartella, p, uscita, esegui_scheda_persona});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(dal(true, "Il giorno della proposta: la versione della scheda persona in vigore quel giorno e i suoi giorni della settimana."));
        DefinizioneParametro sc = scheda(false, "Solo questa scheda persona (SP-000001).");
        sc.incompatibili = {"--persona"};
        p.push_back(sc);
        DefinizioneParametro pe = persona(false, "Solo le schede di questa persona (anche unita a un'altra).");
        pe.incompatibili = {"--scheda"};
        p.push_back(pe);
        p.push_back(interruttore("--tutti", "Propone anche per le schede che hanno gia' un legame quel giorno.",
                                 [](Parametri& par, const std::string&) { par.tutti = true; }));
        c.push_back({"proponi-legami",
                     "La proposta dei legami: per ogni scheda persona con viaggi della nostra ditta e senza legame il --dal, giorno per giorno della "
                     "settimana, le schede servizio dello stesso committente e della stessa azienda che passano dal luogo dove la persona sale e poi da "
                     "quello dove scende (o fino a un punto di trasbordo autorizzato: da completare), ordinate per vicinanza all'orario della persona "
                     "(nessuna esclusa), e le righe pronte per kzero conferma-legami (solo i giorni con un candidato solo). Senza candidati, forse la "
                     "stessa casa con due codici (K-CTR-243). Solo codici, uguale per ogni utente. Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"proposte_legami", 2}, esegui_proponi_legami});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        DefinizioneParametro sc = scheda(false, "Solo questa scheda persona (SP-000001).");
        sc.incompatibili = {"--persona"};
        p.push_back(sc);
        DefinizioneParametro pe = persona(false, "Solo le schede di questa persona (anche unita a un'altra).");
        pe.incompatibili = {"--scheda"};
        p.push_back(pe);
        p.push_back(dal(false, "Il primo giorno (con --al; senza, il periodo del pacchetto)."));
        p.push_back(al(false, "L'ultimo giorno (con --dal)."));
        c.push_back({"legami-persona",
                     "I legami delle schede persona: la storia (anche le voci sostituite e tolte) e, per giorno della settimana e periodo, nei giorni in "
                     "cui la persona viaggia con la nostra ditta, la scheda servizio e i due passaggi con le loro ore, o perche' il legame non vale, o "
                     "che manca; dal K-035 la finestra del centro sull'ora della scheda (uguale all'orario della persona, dentro, fuori dall'orario "
                     "del centro, fuori dalla regola o non controllabile e perche'); dal K-037 l'ora della scheda contro l'orario della ditta e i "
                     "visti sull'ora; dal K-038 la catena: la scheda A con la sua ora al trasbordo, poi la scheda B con le ore al trasbordo e al "
                     "centro e l'attesa in minuti (negativa: la scheda B passa prima della A), o la persona consegnata a (ricevuta da) un'altra ditta, "
                     "o perche' la parte B non vale. Solo codici. Se una deroga copre l'ora fuori dalla regola, o e' scaduta, solo con i dati "
                     "particolari (--includi-dati-particolari, entro i permessi): senza, la stessa uscita con o senza deroga. Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"legami_persona", 6}, esegui_legami_persona});
    }
    {
        std::vector<DefinizioneParametro> p{parametro_formato(), parametro_password_da_ingresso(), parametro_utente(false),
                                            parametro_dati_personali(), parametro_dati_particolari()};
        p.push_back(parametro_codice("--contratto", "Solo le schede di questo contratto.", false,
                                     [](Parametri& par, const std::string& v) { par.contratto = v; }));
        p.push_back(persona(false, "Solo le schede di questa persona (anche unita a un'altra)."));
        p.push_back(scheda(false, "Solo questa scheda (SP-000001)."));
        p.push_back(parametro_data_valore("--data", false,
                                          "Un giorno: per ogni scheda il viaggio di quel giorno (orario del committente e della ditta, chi lo fa, "
                                          "sospensione, consegna).",
                                          [](Parametri& par, const std::string& v) { par.data = kzero::day_from_text(v); }));
        c.push_back({"schede-persona",
                     "L'elenco delle persone e delle schede persona: per ogni scheda le versioni (periodo, verso, partenza, arrivo, giorni con "
                     "l'ora del committente, ditte, chi fa i viaggi), le scelte della ditta (orario, chi fa), le sospensioni e le eccezioni alla "
                     "consegna; dal K-032 il luogo che conta (scuola o centro, calendario), la finestra di ogni giorno della settimana (orario del centro, "
                     "regola e da dove viene, accordi, orari autorizzati, bordo della ditta, o perche' non si controlla) e le deroghe (dato "
                     "particolare). Con --data il viaggio di quel giorno, con il calendario e il giudizio dell'orario. Nomi e case solo con i dati "
                     "personali e particolari insieme. Legge soltanto.",
                     {{"cartella", kCartellaPacchetto}}, p, Schema{"elenco_schede_persona", 3}, esegui_schede_persona});
    }
    return c;
}

std::vector<DefinizioneComando> crea_comandi() {
    std::vector<DefinizioneComando> c = {
        {"controlla",
         "Controlla un pacchetto dati: forma dei file (schemi), codici e riferimenti, calendari, orari delle corse, "
         "persone a bordo, trasbordi, coincidenze, attese e regolamenti. Elenca errori e avvisi con codice K-CTR e "
         "posizione, poi un riepilogo; esce con 1 se trova errori (gli avvisi non bloccano).",
         {{"cartella", "Cartella del pacchetto dati, con il manifesto pacchetto.json."}},
         {parametro_formato(), parametro_dati_personali(), parametro_dati_particolari(), parametro_utente(false),
          parametro_password_da_ingresso()},
         {"controlla", 6},
         esegui_controlla},
        {"descrivi",
         "Descrive il programma: comandi, argomenti, parametri, schemi JSON, file dei pacchetti dati, codici di uscita, "
         "di errore e dei controlli.",
         {},
         {parametro_formato()},
         {"descrivi", 6},
         esegui_descrivi},
        {"dimostrazione",
         "Stampa di prova con il pacchetto dimostrativo esempi/demo (dati inventati, incorporato nel programma): "
         "pacchetto, mezzi, luoghi, servizi, corse e alcune regole del mestiere applicate ai dati.",
         {},
         {parametro_formato(), parametro_dati_personali(), parametro_dati_particolari()},
         {"dimostrazione", 3},
         esegui_dimostrazione},
        {"giornata",
         "Mostra la giornata di un giorno del pacchetto: per ogni turno chi lo fa e da dove viene l'assegnazione "
         "(rotazione, servizio fisso, assegnazione del singolo giorno), il mezzo, le corse (intere o a pezzi) e le "
         "attivita' in ordine con i passaggi, i tempi fermi e i km; i turni scoperti o senza mezzo con il motivo; i "
         "totali. Con --persona o --mezzo solo quella persona o quel mezzo. Se il pacchetto ha errori nei dati non mostra "
         "nulla e rimanda a kzero controlla (gli avvisi e gli errori del piano degli orari non bloccano).",
         {{"cartella", "Cartella del pacchetto dati, con il manifesto pacchetto.json."}},
         {parametro_formato(), parametro_dati_personali(), parametro_dati_particolari(), parametro_data(), parametro_persona(),
          parametro_mezzo(), parametro_utente(false), parametro_password_da_ingresso()},
         {"giornata", 8},
         esegui_giornata},
        {"ore",
         "Mostra gli orari di lavoro delle persone, giorno per giorno, in un giorno (--data) o in un periodo (--dal e --al): "
         "turni, inizio e fine, minuti per categoria di tempo (guida, altre mansioni, disponibilita', reperibilita', "
         "interruzione), lavoro contato da ogni regime (es. lavoro effettivo, orario di lavoro), notturno, riposo prima della "
         "giornata, quali leggi e contratti collettivi valgono e perche', i rientri con la chiave dell'azienda o della persona; "
         "per settimana guida, lavoro e riposo; i totali del periodo e la media tra le persone; i problemi degli orari con gli "
         "stessi codici di kzero controlla. Le regole che guardano fuori dal periodo del pacchetto si verificano solo in parte, "
         "mai \"regolare\". Se il pacchetto ha errori nei dati non mostra nulla (gli errori del piano degli orari no).",
         {{"cartella", "Cartella del pacchetto dati, con il manifesto pacchetto.json."}},
         {parametro_formato(), parametro_dati_personali(), parametro_dati_particolari(), parametro_data_o_periodo(),
          parametro_periodo(true), parametro_periodo(false), parametro_persona_ore(), parametro_utente(false),
          parametro_password_da_ingresso()},
         {"ore", 4},
         esegui_ore},
        {"versione",
         "Mostra la versione del programma.",
         {},
         {parametro_formato()},
         {"versione", 1},
         esegui_versione},
    };
    for (DefinizioneComando& x : comandi_cassaforte()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_elenco()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_schede()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_punti()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_posti()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_ditta()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_linee()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_preavvisi()) c.push_back(std::move(x));   // K-048
    for (DefinizioneComando& x : comandi_turni()) c.push_back(std::move(x));
    for (DefinizioneComando& x : comandi_persone()) c.push_back(std::move(x));
    for (auto& comando : c)
        std::sort(comando.parametri.begin(), comando.parametri.end(),
                  [](const DefinizioneParametro& a, const DefinizioneParametro& b) { return a.nome < b.nome; });
    std::sort(c.begin(), c.end(),
              [](const DefinizioneComando& a, const DefinizioneComando& b) { return a.nome < b.nome; });
    return c;
}

}  // namespace

const std::vector<DefinizioneComando>& comandi() {
    static const std::vector<DefinizioneComando> tabella = crea_comandi();
    return tabella;
}

const DefinizioneComando* trova_comando(const std::string& nome) {
    for (const auto& c : comandi())
        if (c.nome == nome) return &c;
    return nullptr;
}

std::string nomi_comandi() {
    std::string s;
    for (const auto& c : comandi()) s += (s.empty() ? "" : ", ") + c.nome;
    return s;
}

std::string forma_comando(const DefinizioneComando& c) {
    std::string s = std::string(kNomeProgramma) + " " + c.nome;
    for (const auto& a : c.argomenti) s += " <" + a.nome + ">";
    return s + " [parametri]";
}

const std::vector<Schema>& schemi_ritirati() {
    // Versioni non piu' prodotte: i file restano in docs/schema per controllare le uscite salvate prima.
    static const std::vector<Schema> s = {
        {"controlla", 1},     {"controlla", 2},     {"controlla", 3}, {"controlla", 4}, {"controlla", 5},
        {"descrivi", 1},      {"descrivi", 2},      {"descrivi", 3},  {"descrivi", 4},  {"descrivi", 5},
        {"dimostrazione", 1}, {"dimostrazione", 2},
        {"elenco", 1},        {"sblocco", 1},
        {"schede", 1},        {"schede", 2},        {"schede", 3},        {"schede", 4},
        {"giornata", 1},      {"giornata", 2},      {"giornata", 3},  {"giornata", 4},  {"giornata", 5},
        {"ore", 1},           {"ore", 2},
        {"posti_liberi", 1},  {"confronto_schede", 1},   // K-029: l'origine della scheda e il Nr vuoto per le schede della ditta
        {"scheda_persona", 1}, {"elenco_schede_persona", 1},    // K-032: finestre, calendario e deroghe
        {"scheda_persona", 2}, {"elenco_schede_persona", 2},    // K-033: casa e punti della persona
        {"scheda_persona", 3},                                  // K-034, punto 0: il luogo privato del punto tolto
        {"posti_liberi", 2},  {"confronto_schede", 2},          // K-034: le persone legate
        {"legami_persona", 1},                                  // K-035: la finestra sull'ora della scheda
        {"scheda_persona", 4}, {"legami_persona", 2},           // K-037: l'ora diversa e il visto sull'ora
        {"scheda_persona", 5}, {"proposte_legami", 1},          // K-038: la catena A -> B
        {"legami_persona", 3},
        {"scheda_persona", 6}, {"legami_persona", 4},           // K-039: finestre, ora e visto sulla scheda B
        {"scheda_persona", 7}, {"lettura_schede_persona", 1},   // K-040: i luoghi ricordati delle schede utente
        {"legami_persona", 5},                                  // K-041: i massimi dell'attesa al trasbordo
        {"posti_liberi", 3},  {"decisione_giro", 1}, {"scheda_ditta", 1},   // K-043: i problemi sui dati particolari, il numero dei disabili
        {"linea", 1},         {"elenco_linee", 1},              // K-046: i cambi temporanei delle linee
        {"giornata", 6}, {"ore", 3}, {"turno", 1}, {"elenco_turni", 1}, {"linea", 2}, {"elenco_linee", 2},   // K-048: le corse annullate
        {"elenco_turni", 2}, {"linea", 3}, {"giornata", 7}};   // K-049: i turni seguono le linee
    return s;
}

std::vector<Schema> schemi() {
    std::vector<Schema> s;
    for (const auto& c : comandi()) s.push_back(c.schema);
    s.push_back(schema_errore());
    const auto chiave = [](const Schema& x) { return std::tie(x.nome, x.versione); };
    std::sort(s.begin(), s.end(), [&](const Schema& a, const Schema& b) { return chiave(a) < chiave(b); });
    s.erase(std::unique(s.begin(), s.end(), [&](const Schema& a, const Schema& b) { return chiave(a) == chiave(b); }),
            s.end());
    return s;
}

}  // namespace kzero::api
