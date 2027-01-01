// K-Zero API - elenco dei file di un pacchetto dati (vedi formato_dati.hpp e docs/formato-dati.md).
#include "formato_dati.hpp"

namespace kzero::api {

const std::vector<FileDati>& file_dati() {
    static const std::vector<FileDati> elenco = {
        {"pacchetto.json", "pacchetto", {1, 2, 3}, true,
         "Manifesto: aziende, periodo, origine, livello dei dati, fuso orario, valuta, impostazioni, cassaforte; dalla versione 3 i "
         "falsi allarmi sui testi comuni."},
        {"aziende.json", "aziende", {1, 2, 3, 4, 5, 6, 7, 8, 9}, false,
         "Elenchi e impostazioni di ogni azienda: attivita', assenze, fermi, competenze, norme, ricovero, abbinamento; dalla "
         "versione 2 le categorie di tempo, le soste non scritte, le scelte sugli orari e la chiave del rientro; dalla versione 3 il "
         "tipo di servizio ncc nel modo delle corse; dalla versione 4 le parole sulla salute dell'azienda; dalla versione 5 il bordo "
         "della ditta sulle finestre dei centri; dalla versione 6 l'attesa massima della ditta al trasbordo; dalla versione 7 i metri "
         "sotto cui due luoghi sono lo stesso posto per il mezzo; dalla versione 8 come si trattano le corse di linea annullate; dalla versione 9 i minuti minimi prima "
         "della partenza, i giorni del segno su un orario nuovo e le attivita' che si adattano alla corsa."},
        {"norme.json", "norme", {1, 2, 3, 4}, false,
         "Norme di un paese: abilitazioni, usi dei mezzi, requisiti per guidare, usi per tipo di servizio, con la fonte; dalla "
         "versione 2 le leggi e i contratti collettivi sugli orari di lavoro (regimi) e i cambi dell'ora; dalla versione 3 il tipo "
         "di servizio ncc e i servizi occasionali tipo per tipo; dalla versione 4 le parole sulla salute del paese."},
        {"luoghi.json", "luoghi", {1, 2, 3, 4}, false,
         "Luoghi pubblici (fermate, scuole, centri, rimesse...) e luoghi privati; dalla versione 3 l'indirizzo dei luoghi privati a campi "
         "(via, civico, frazione, cap); dalla versione 4 i limiti di accesso anche sui luoghi privati, con la causa e i periodi."},
        {"tratti.json", "tratti", {1}, false, "Tratti di strada tra due luoghi con i loro limiti."},
        {"regolamenti.json", "regolamenti", {1, 2, 3, 4, 5, 6, 7}, false,
         "Regolamenti di un territorio o di un committente; dalla versione 4 gli usi dei mezzi per i passeggeri in piedi; dalla "
         "versione 5 la finestra oraria dei centri per tipo di centro; dalla versione 6 il documento per salire fuori casa; dalla "
         "versione 7 l'attesa massima al trasbordo."},
        {"festivita.json", "festivita", {1}, false, "Calendari delle festivita' di un paese o di un territorio, con la fonte."},
        {"calendari.json", "calendari", {1, 2}, false,
         "Calendari: giorni in cui valgono servizi, corse e turni; possono aggiungere o togliere altri calendari e le festivita'."},
        {"scuole.json", "scuole", {1, 2}, false,
         "Scuole e centri: grado o tipo, orari, attese concordate; dalla versione 2 il calendario della scuola o del centro."},
        {"committenti.json", "committenti", {1, 2}, false,
         "Committenti: enti e, dalla versione 2, committenti privati (persone: nome e nota sono dati personali)."},
        {"contratti.json", "contratti", {1}, false, "Contratti, senza importi."},
        {"gruppi_servizi.json", "gruppi_servizi", {1}, false, "Gruppi di servizi (es. lotti)."},
        {"servizi.json", "servizi", {1, 2, 3, 4}, false,
         "Servizi con la loro domanda e le competenze richieste; dalla versione 3 il tipo ncc (noleggio con conducente); dalla "
         "versione 4 il servizio individualizzato (per una persona sola)."},
        {"corse.json", "corse", {1}, false, "Corse con i passaggi, i trasbordi e le coincidenze."},
        {"mezzi.json", "mezzi", {1, 2, 3}, false,
         "Mezzi delle aziende: posti, attrezzature, costi, uso della carta di circolazione, distrazioni, prestiti."},
        {"rimesse.json", "rimesse", {1}, false, "Rimesse e ricoveri."},
        {"tempi_sosta.json", "tempi_sosta", {1}, false, "Tempi di sosta alle fermate."},
        {"persone.json", "persone", {1, 2}, false,
         "Persone (autisti e assistenti): ruoli, rapporto, ore, disponibilita', abilitazioni, competenze, preferenze; dalla "
         "versione 2 le scelte sugli orari, la chiave del rientro e le giornate prima del pacchetto."},
        {"assenze.json", "assenze", {1}, false, "Assenze programmate delle persone: periodo e tipo, mai la causa."},
        {"fermi.json", "fermi", {1}, false, "Fermi programmati dei mezzi (es. revisione)."},
        {"turni.json", "turni", {1, 2, 3}, false,
         "Turni del giorno: mezzo, corse intere o a pezzi, attivita' senza passeggeri, calendario, competenze; dalla versione 2 la storia di "
         "ogni turno (le versioni con i loro periodi), la sua chiusura, i giorni della settimana e le corse a cui serve un'attivita'; dalla "
         "versione 3 le attivita' che valgono solo con certe corse di linea, o non con loro."},
        {"rotazioni.json", "rotazioni", {1}, false, "Rotazioni: cicli di passi (giorni o mesi) con i turni di ogni persona."},
        {"servizi_fissi.json", "servizi_fissi", {1}, false, "Servizi fissi: un turno sempre alla stessa persona, con i suoi giorni."},
        {"assegnazioni.json", "assegnazioni", {1}, false, "Assegnazioni del singolo giorno: persona, mezzo o tutti e due."},
        {"blocchi.json", "blocchi", {1}, false, "Blocchi: corse legate a un mezzo (mezzo fisso o tutto fisso), per il calcolo."},
        {"profili_elenchi.json", "profili_elenchi", {1}, false,
         "Profili di lettura dell'elenco utenti di un committente (K-019): titoli, parole, sigle e separatori del suo file."},
        {"elenco_utenti.json", "elenco_utenti", {1, 2, 3}, false,
         "Elenco utenti dei committenti come lo mandano (K-019): casa, scuola, stato, fermata indicata, ditta e orari di ogni "
         "tratta, sblocchi; dalla versione 2 le modifiche a mano; dalla versione 3 gli sblocchi per giorni e periodo, i punti degli "
         "utenti (scheda e passaggio, da quando) e i periodi in cui un utente non frequenta. Solo nel livello completo."},
        {"profili_schede.json", "profili_schede", {1, 2, 3, 4}, false,
         "Profili di lettura delle schede dei servizi di un committente (K-021): fogli, titoli, parole, cadenze e separatori del "
         "modello in cui si copiano le schede; dalla versione 2 il foglio delle interruzioni; dalla versione 3 le regole del tipo, la "
         "colonna dei disabili e il tipo tra i dati particolari; dalla versione 4 la colonna del mezzo della scheda (la targa)."},
        {"schede_servizi.json", "schede_servizi", {1, 2, 3, 4}, false,
         "Registro delle schede dei servizi lette (K-021): per ogni scheda le versioni, con la copia letta, da quando a quando "
         "valgono e gli elementi del pacchetto fatti dalla scheda; dalla versione 2 le interruzioni della scheda; dalla versione 3 il "
         "tipo scelto e il numero dei disabili (dati particolari); dalla versione 4 il mezzo della scheda (la targa scritta, il mezzo "
         "riconosciuto e le letture che l'hanno aggiunto)."},
        {"stradari.json", "stradari", {1}, false,
         "Stradari delle aziende (K-027): per ogni via il punto di raccolta degli utenti che abitano li', per tutti, per un grado o "
         "per una scuola. Una delle fonti della proposta dei punti degli utenti."},
        {"schede_ditta.json", "schede_ditta", {1}, false,
         "Schede della ditta (K-029): le schede che la ditta scrive a mano (da zero o copiando una scheda), dentro un contratto; per ogni "
         "versione la storia degli stati (bozza, mandata, accettata, respinta, ritirata), il legame con le schede del committente di cui "
         "prende il posto e le scelte tra due schede legate. Conta nei conti solo una versione accettata, dal giorno da cui vale."},
        {"profili_schede_persona.json", "profili_schede_persona", {1}, false,
         "Profili di lettura delle schede persona di un committente (K-031): il foglio, i titoli su una o due righe (con le caselle unite), "
         "le colonne, i giorni, le forme di anni, date e ore, le parole, chi fa i viaggi senza ditte scritte e la tabella delle ditte."},
        {"schede_persona.json", "schede_persona", {1, 2, 3, 4, 5, 6, 7}, false,
         "Schede persona (K-031): la domanda di trasporto di una persona, una scheda per verso, con le versioni (lette o scritte a mano), "
         "le persone e le decisioni (stessa persona o diverse), le scelte della ditta sull'orario e su chi fa il viaggio, le sospensioni "
         "e le eccezioni alla consegna di base; dalla versione 2 le deroghe alla finestra oraria del centro; dalla versione 3 la storia delle "
         "case, i punti fuori casa, le correzioni degli indirizzi e gli indirizzi del file visti; dalla versione 4 i legami delle schede persona "
         "con le schede servizio; dalla versione 5 i visti sull'ora; dalla versione 6 la catena A -> B dei legami (scheda B o altra ditta). "
         "Solo nel livello completo."},
        {"linee.json", "linee", {1, 2, 3, 4}, false,
         "Registro delle linee (K-045): i lotti, le linee affidate dal committente (con la loro fine) e le corse di linea con le loro versioni "
         "nel tempo: linee fatte e pezzi, giorni, fermate, orari, km, coincidenze; dalla versione 2 i cambi temporanei di una corsa (deviazioni, "
         "interruzioni e date aggiunte); dalla versione 3 la conferma scritta di un'interruzione, le sue scelte e i giorni da riorganizzare; dalla versione 4 le fermate che una "
         "versione faceva prima di una correzione. Da qui "
         "i comandi fanno servizi, corse e calendari."},
        {"preavvisi.json", "preavvisi", {1}, false,
         "Preavvisi (K-048): corse che potrebbero non farsi, con i giorni e il motivo. Non cambiano ne' orari ne' conti: chi le fa si presenta comunque."},
        {"giri.json", "giri", {1}, false,
         "Decisioni dell'azienda sui giri delle schede (K-028): i limiti dei posti (per mezzo, per servizio del committente, per giro) "
         "e le scelte per i giri oltre il limite (secondo giro, mezzo piu' grande, per ora salgono tutti)."},
    };
    return elenco;
}

const FileDati* file_dati_per_nome(const std::string& file) {
    for (const auto& f : file_dati())
        if (f.file == file) return &f;
    return nullptr;
}

}  // namespace kzero::api
