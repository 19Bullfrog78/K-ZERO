# Codici di errore di kzero

Questi sono gli errori **del programma** (riga di comando sbagliata, cartella inesistente, guasti).
I problemi **nei dati** di un pacchetto hanno un catalogo a parte, con codici `K-CTR-nnn`: vedi
[controlli.md](controlli.md).

Ogni errore ha:
- un **codice fisso** `K-ERR-nnn`: non cambia mai e non viene mai riusato per un altro errore;
- un **messaggio in italiano** che spiega il caso preciso (cosa non va e come si scrive giusto);
- la **posizione** (file, riga, colonna) quando esiste.

Il **codice di uscita** del programma dice di che tipo e' l'errore:

| Uscita | Significato |
|---|---|
| 0 | riuscito |
| 1 | errore nei dati |
| 2 | errore nei parametri |
| 3 | errore interno |

Dove va l'errore:
- il risultato va sull'uscita standard; l'errore va sull'**uscita di errore**, e il risultato resta vuoto
  (`kzero controlla` su un pacchetto con errori nei dati non e' un errore del programma: il resoconto va
  sull'uscita standard e il codice di uscita e' 1);
- con `--formato json` anche l'errore e' un documento JSON (schema `errore`,
  file [schema/errore.v1.schema.json](schema/errore.v1.schema.json)); se `--formato json` e' scritto
  ma la riga di comando e' sbagliata, l'errore e' comunque in JSON.

Esempio in testo:

```
$ kzero versione --colore
Errore K-ERR-003: Parametro sconosciuto per il comando 'versione': '--colore'. Parametri ammessi: --formato. Elenco completo di comandi e parametri: kzero descrivi.
```

Esempio in JSON (`kzero pianifica --formato json`, codice di uscita 2):

```json
{
  "schema": "errore",
  "schema_versione": 1,
  "codice_uscita": 2,
  "errori": [
    {
      "codice": "K-ERR-002",
      "messaggio": "Comando sconosciuto: 'pianifica'. Uso: kzero <comando> [argomenti] [parametri]. Comandi disponibili: controlla, descrivi, dimostrazione, versione. Elenco completo di comandi e parametri: kzero descrivi."
    }
  ]
}
```

Gli errori del programma non sanno quali parametri sono stati scritti: la loro posizione non nomina mai un file di
dati che, tutto intero, e' un dato personale (es. `assenze.json`, vedi controlli.md). Oggi nessun errore K-ERR ha una
posizione in un file di dati.

Quando l'errore ha una posizione, nel testo compare tra parentesi
(`Errore K-ERR-nnn (mezzi.csv, riga 3, colonna 5): ...`) e nel JSON nel campo `posizione`
(`"posizione": {"file": "mezzi.csv", "riga": 3, "colonna": 5}`), con le sole parti note.

## Elenco completo

Questo elenco deve coincidere con `kzero descrivi`: una prova automatica
(`documentazione.errori_e_schemi`) controlla le prime tre colonne.
Un nuovo errore prende il codice successivo all'ultimo.

| Codice | Uscita | Descrizione | Quando succede | Cosa fare |
|---|---|---|---|---|
| K-ERR-001 | 2 | Manca il comando | Non c'e' nessun argomento, oppure il primo argomento e' un parametro (es. `kzero --formato json versione`). | Scrivere il comando subito dopo `kzero`: `kzero <comando> [parametri]`. |
| K-ERR-002 | 2 | Comando sconosciuto | Il primo argomento non e' un comando di kzero. | Usare uno dei comandi elencati nel messaggio o da `kzero descrivi`. |
| K-ERR-003 | 2 | Parametro sconosciuto | Un parametro che il comando non conosce (es. `--colore`, o `--includi-dati-personali` con `versione`). | Usare solo i parametri elencati nel messaggio. |
| K-ERR-004 | 2 | Argomento non previsto | Un valore senza parametro (es. `kzero versione extra`), due comandi insieme, oppure `--`. | Togliere l'argomento in piu'; dare un solo comando alla volta. |
| K-ERR-005 | 2 | Manca il valore del parametro | Un parametro che vuole un valore e' scritto senza (es. `--formato` alla fine, o `--formato=`). | Aggiungere uno dei valori ammessi elencati nel messaggio. |
| K-ERR-006 | 2 | Valore non ammesso | Il valore non e' fra quelli ammessi (es. `--formato xml`). | Usare uno dei valori ammessi elencati nel messaggio. |
| K-ERR-007 | 2 | Parametro ripetuto | Lo stesso parametro e' scritto due volte. | Scriverlo una volta sola. |
| K-ERR-008 | 2 | Il parametro non accetta valori | Un interruttore e' scritto con un valore (es. `--includi-dati-personali=no`). | Scrivere l'interruttore da solo, oppure toglierlo. |
| K-ERR-009 | 3 | Errore interno | Un guasto del programma, non un errore di chi lo usa. | Segnalare il problema con la riga di comando usata. |
| K-ERR-010 | 3 | Impossibile scrivere il risultato | Il risultato non si riesce a scrivere (es. disco pieno, uscita chiusa). | Controllare dove si sta scrivendo il risultato e riprovare. |
| K-ERR-011 | 2 | Manca un argomento | Un comando che vuole un argomento e' scritto senza (es. `kzero controlla` senza la cartella). | Scrivere l'argomento come indicato nel messaggio (es. `kzero controlla <cartella>`). |
| K-ERR-012 | 1 | Cartella del pacchetto non trovata | La cartella indicata a `kzero controlla` o `kzero giornata` non esiste o non e' una cartella. | Indicare la cartella che contiene il manifesto `pacchetto.json`. |
| K-ERR-013 | 2 | Manca un parametro obbligatorio | Un comando che vuole sempre un parametro e' scritto senza (es. `kzero giornata esempi/demo` senza `--data`). | Aggiungere il parametro come indicato nel messaggio (es. `--data 2026-10-15`). |
| K-ERR-014 | 2 | Valore scritto nella forma sbagliata | Il valore di un parametro non ha la forma richiesta: una data che non e' AAAA-MM-GG o che non esiste (es. `--data 2026-02-30`), un codice con caratteri non ammessi (es. `--persona "P A"`). | Scrivere il valore nella forma indicata nel messaggio. |
| K-ERR-015 | 2 | Parametri che non si possono usare insieme | Due parametri che si escludono sono scritti insieme (es. `--persona` e `--mezzo` in `kzero giornata`). | Tenere uno dei due. |
| K-ERR-016 | 2 | Data fuori dal periodo del pacchetto | La data chiesta (es. a `kzero giornata`, o `--data`, `--dal`, `--al` di `kzero ore`) non sta nel periodo del manifesto del pacchetto: il pacchetto non dice nulla di quel giorno. | Scegliere una data del periodo, scritto nel messaggio, oppure usare il pacchetto del periodo giusto. |
| K-ERR-017 | 2 | Persona o mezzo non presente nel pacchetto | Il codice dato a `--persona` o a `--mezzo` non c'e' in `persone.json` o in `mezzi.json`. | Controllare il codice (le maiuscole contano). |
| K-ERR-018 | 1 | Il pacchetto ha errori nei dati | Un comando che mostra un risultato calcolato dai dati (es. `kzero giornata`, `kzero ore`) trova errori nel pacchetto: un risultato su dati sbagliati sarebbe falsato, ed e' peggio di nessun risultato. Gli avvisi non bloccano; dal K-011 nemmeno gli errori del piano (le violazioni delle regole sugli orari, docs/controlli.md), perche' quei comandi servono a correggerli. | Correggere gli errori elencati da `kzero controlla <cartella>`, poi riprovare. |
| K-ERR-019 | 2 | Password non disponibile (nessun terminale e niente --password-da-ingresso) | Un comando sulla cassaforte deve chiedere una password, ma il programma non ha un terminale (es. lanciato da un altro programma) e non c'e' `--password-da-ingresso`; oppure l'ingresso standard finisce prima delle password attese. La password non si scrive mai come parametro ne' in una variabile d'ambiente. | Lanciare il comando da un terminale, oppure passare le password sull'ingresso standard, una per riga, con `--password-da-ingresso`. |
| K-ERR-020 | 2 | Password nuova non ammessa | Una password nuova e' troppo corta (meno di 15 caratteri), troppo lunga, comune, prevedibile (es. fatta del codice dell'utente) o con caratteri non ammessi; oppure, dal terminale, le due volte non coincidono. Il messaggio dice quale regola (docs/sicurezza.md). | Scegliere un'altra password: una frase lunga e' la scelta migliore. |
| K-ERR-021 | 2 | Utente sconosciuto nella cassaforte | Il codice dato a `--utente` (o a `--utente-da-togliere`, `--per-utente`) non e' tra gli utenti della cassaforte. | Controllare il codice (le maiuscole contano); `kzero cassaforte` elenca gli utenti. |
| K-ERR-022 | 2 | Password sbagliata | La password non apre la fessura dell'utente (oppure la fessura e' stata cambiata da fuori di K-Zero: le due cose non si possono distinguere). Nessun dato si apre. Non c'e' recupero: un altro utente con gli stessi permessi puo' dare una password nuova (`kzero password --per-utente`). | Riprovare con la password giusta. |
| K-ERR-023 | 2 | Permesso mancante | Si chiede qualcosa oltre i permessi dell'utente: `--includi-dati-personali` o `--includi-dati-particolari` senza quel permesso; dare a un altro utente permessi che non si hanno; togliere o cambiare la password di un utente con permessi che non si hanno; richiudere, cambiare la conservazione o cancellare senza i permessi di tutte e due le classi. | Chiedere a un utente con quei permessi. |
| K-ERR-024 | 1 | Cassaforte vuota, troncata o rovinata | Il file `cassaforte.kzc` non e' una cassaforte di K-Zero, oppure e' vuoto, troncato o rovinato (es. copia interrotta). Nessun dato si apre. | Rimettere una copia buona del pacchetto. |
| K-ERR-025 | 1 | Cassaforte di una versione del formato sconosciuta | La cassaforte e' stata scritta da un programma K-Zero piu' recente, con una versione del formato che questo programma non conosce. | Usare un programma K-Zero aggiornato. |
| K-ERR-026 | 1 | Cassaforte di un altro pacchetto | Il codice della cassaforte non e' quello scritto nel manifesto: la cassaforte viene da un'altra cartella. | Rimettere la cassaforte di questo pacchetto. |
| K-ERR-027 | 1 | Parametri della password assurdi o sotto il minimo | La fessura dell'utente chiede parametri di Argon2id fuori da quelli che il programma accetta: troppo bassi (abbassati da fuori, per rendere la password piu' facile da indovinare) o assurdi (es. memoria enorme, per bloccare il PC). Rifiutati prima di calcolare. | Rimettere una copia buona del pacchetto. |
| K-ERR-028 | 1 | Cassaforte cambiata da fuori di K-Zero | L'intestazione, una busta, la storia delle chiavi, gli elenchi dei permessi o le sezioni dei dati non sono autentici: qualcuno ha cambiato il file con un altro programma (es. un utente aggiunto da chi non ha una password, una chiave pubblica sostituita, un permesso alzato a mano). Nessun dato si apre e nessuna chiave si consegna. | Rimettere una copia buona del pacchetto e capire chi ha cambiato il file. |
| K-ERR-029 | 1 | Registro degli accessi mancante, rovinato o cambiato | Il file `registro.kzr` manca, e' rovinato, e' di un'altra cassaforte, ha la catena delle voci rotta o meno voci di quelle che la cassaforte ricorda. I dati non si aprono: ogni apertura deve essere scritta nel registro. | Rimettere una copia buona del pacchetto (cassaforte e registro insieme). |
| K-ERR-030 | 1 | Scrittura sul disco non riuscita (registro, cassaforte o file) | Un file non si riesce a scrivere o la cartella non si riesce a bloccare (disco pieno, permessi, disco di rete che non permette il blocco). Se e' la voce del registro, i dati non si mostrano. Il file di prima resta intero. | Controllare spazio e permessi della cartella e riprovare. |
| K-ERR-031 | 2 | Il pacchetto non ha una cassaforte | Un comando della cassaforte (es. `kzero registro`), o `--utente`, su un pacchetto senza cassaforte. | Chiudere prima il pacchetto (`kzero chiudi`), oppure togliere `--utente`. |
| K-ERR-032 | 2 | Il pacchetto ha una cassaforte: serve --utente | Il pacchetto ha i dati personali nella cassaforte: per aprirla serve sapere chi la apre. | Aggiungere `--utente <codice>`; la password si chiede dopo. |
| K-ERR-033 | 2 | La cartella da scrivere c'e' gia' | `kzero chiudi` e `kzero esporta` scrivono sempre in una cartella nuova, per non mescolare mai dati in chiaro e dati chiusi. | Indicare con `--scrivi` una cartella che non c'e' ancora. |
| K-ERR-034 | 1 | Manifesto da aggiornare alla versione 2 prima di chiudere | Il manifesto del pacchetto da chiudere e' della versione 1, che non ha la dichiarazione della cassaforte ne' la scelta `porta_a_porta_sensibile`. La scelta e' dell'utente: il programma non la fa da solo. | Portare `pacchetto.json` alla versione 2 (docs/formato-dati.md) e riprovare. |
| K-ERR-035 | 1 | Dati riaperti diversi dall'originale: niente scritto | Dopo la chiusura (o la richiusura) il pacchetto riaperto non da' gli stessi dati dell'originale: di solito due elementi con lo stesso codice, che la cassaforte non saprebbe distinguere. Nella cartella non resta niente di nuovo. | Correggere i codici ripetuti (kzero controlla) e riprovare. |
| K-ERR-036 | 2 | Modifica degli utenti non ammessa | Un utente con quel codice c'e' gia'; oppure si vuole togliere l'ultimo utente, o l'ultimo che legge i dati personali o particolari (i dati si perderebbero: per togliere tutto c'e' `kzero cancella`). | Scegliere un altro codice, o aggiungere prima un altro utente con quel permesso. |
| K-ERR-037 | 1 | Pacchetto in chiaro diverso da quello chiuso | `kzero richiudi` riceve un pacchetto in chiaro con un altro codice di pacchetto, o che dichiara gia' una cassaforte: non e' l'uscita in chiaro di quel pacchetto. | Richiudere l'uscita in chiaro giusta (`kzero esporta`). |
| K-ERR-038 | 1 | Il manifesto dichiara una cassaforte che manca | Un comando della cassaforte su un pacchetto il cui manifesto dichiara la cassaforte, ma il file `cassaforte.kzc` non c'e' (es. cartella copiata a meta'). | Rimettere il file della cassaforte preso dalla stessa copia del pacchetto. |
| K-ERR-039 | 2 | Periodo che finisce prima di cominciare | In `kzero ore` il giorno di `--al` viene prima di quello di `--dal`. | Scrivere prima il primo giorno (`--dal`), poi l'ultimo (`--al`). |
| K-ERR-040 | 2 | Periodo non scritto o scritto a meta' (--data, oppure --dal e --al) | `kzero ore` vuole un giorno (`--data`) oppure un periodo (`--dal` e `--al` insieme): manca tutto, oppure c'e' solo uno dei due. `--data` insieme a `--dal` o `--al` e' invece K-ERR-015 (parametri che non si possono usare insieme, dalla tabella dei comandi). | Scrivere `--data AAAA-MM-GG`, oppure `--dal AAAA-MM-GG --al AAAA-MM-GG`. |
| K-ERR-041 | 1 | File da leggere non trovato o illeggibile | Il file dato a `kzero leggi-elenco` non c'e', non si puo' leggere (permessi, disco), e' un collegamento che non porta a nessun file oppure non e' un file normale (es. una cartella o un dispositivo: la lettura e' blindata come quella dei file del pacchetto, docs/sicurezza.md). | Indicare il file .xlsx del committente. |
| K-ERR-042 | 1 | File Excel rovinato, cifrato o fuori dai limiti | Il file non e' un file Excel .xlsx (non e' un archivio ZIP, o non ha la cartella di lavoro, il foglio indicato dal profilo, la parte del foglio), oppure e' troncato o rovinato, cifrato, diviso su piu' dischi, ha due parti con lo stesso nome, un metodo di compressione che K-Zero non legge, XML malformato o una dichiarazione DOCTYPE, oppure supera un limite (dimensione del file, byte decompressi in tutto o per parte, rapporto di compressione, parti, righe, colonne, testi): docs/sicurezza.md, "File Excel". Il messaggio dice quale, mai il contenuto delle celle. Niente e' stato letto. | Chiedere al committente il file giusto, o salvarlo di nuovo con Excel come .xlsx senza password. |
| K-ERR-043 | 1 | File nel vecchio formato .xls | Il file e' nel formato .xls di Excel 97-2003, che K-Zero non legge. | Aprirlo con Excel (o un programma simile) e salvarlo come "Cartella di lavoro di Excel (.xlsx)". |
| K-ERR-044 | 1 | Colonna del profilo mancante o ripetuta nel file | Nella prima riga del foglio (i titoli) manca il titolo di una colonna del profilo di lettura, oppure c'e' due volte: forse il committente ha cambiato il file, o il profilo non e' quello giusto. Anche un foglio vuoto. Niente e' stato letto. | Controllare il profilo (`profili_elenchi.json`) o il file; un file nuovo del committente vuole un profilo aggiornato. |
| K-ERR-045 | 2 | Profilo di lettura non presente nel pacchetto | Il codice dato a `--profilo` non c'e' in `profili_elenchi.json`. | Controllare il codice (le maiuscole contano). |
| K-ERR-046 | 2 | La cartella di --scrivi non e' quella del pacchetto | `kzero leggi-elenco`, `kzero sblocco` e le modifiche a mano dell'elenco (K-020: `aggiungi-in-elenco`, `cambia-in-elenco`, `togli-da-elenco`, `rimetti-in-elenco`, `cancella-da-elenco`) cambiano la cassaforte del pacchetto: `--scrivi` deve nominare proprio quella cartella (la stessa dell'argomento). Niente e' stato scritto. | Scrivere in `--scrivi` la cartella del pacchetto; senza `--scrivi`, `kzero leggi-elenco` e le modifiche a mano mostrano soltanto cosa cambierebbe. |
| K-ERR-047 | 1 | Elenco utenti in un pacchetto "solo numeri" | L'elenco utenti ha nomi e case uno per uno: sta solo in un pacchetto di livello "completo". | Usare il pacchetto di livello "completo". |
| K-ERR-048 | 2 | Utente non presente nell'elenco | Il codice dato a `--utente-elenco` di `kzero sblocco` o di una modifica a mano (K-020) non e' un utente dell'elenco del pacchetto. | Controllare il codice (es. U-000012) nell'uscita di `kzero leggi-elenco`. |
| K-ERR-049 | 2 | Sblocco non ammesso | `kzero sblocco` non puo' fare quello che si chiede: la tratta non e' del profilo; per aggiungere, l'utente e' attivo (ha gia' diritto al servizio), il committente non gli da' quella tratta, ha gia' uno sblocco di quella tratta che vale in uno degli stessi giorni (K-027: piu' sblocchi della stessa tratta non hanno giorni in comune), oppure non e' piu' nell'elenco del committente; per togliere, non ha uno sblocco di quella tratta, o ne ha piu' d'uno e `--dal` non dice quale; per chiudere (`--fino-al`, K-027), nessuno sblocco della tratta vale quel giorno. Il messaggio dice quale. | Correggere il comando (per cambiare uno sblocco: prima chiuderlo con `--fino-al`, o toglierlo se era scritto per errore). |
| K-ERR-050 | 2 | Campi della modifica a mano scritti male | I campi di `kzero aggiungi-in-elenco` o `kzero cambia-in-elenco`, scritti sull'ingresso standard (K-020), non si leggono, oppure (K-027) i valori di `kzero assegna-punto`, `conferma-punti`, `non-frequenta` o `sblocco --a-voce` (un punto che non si legge, un giorno che non esiste, una volta che non e' un numero, un motivo che non e' tra quelli fissi, un valore che manca o e' scritto due volte): una riga fuori dai limiti (troppo lunga, troppe righe, testo che non e' UTF-8, un carattere di controllo: docs/sicurezza.md), una riga che non comincia con il nome di un campo e ":", un campo scritto due volte o che il profilo non ha, una parte della casa che manca (la casa si riscrive intera), nome, scuola o stato vuoti o mancanti in un'aggiunta, un valore che non si legge con il profilo (es. una sigla di tratta sconosciuta). Il messaggio dice la riga e il campo, mai il valore. Niente e' cambiato. | Correggere i campi (una riga per campo, `campo: valore`, con le notazioni del file del committente). |
| K-ERR-051 | 2 | Modifica a mano dell'elenco non ammessa | La modifica a mano non si puo' fare: i valori scritti sono quelli che l'utente ha gia'; la data e' prima di quella dell'ultima modifica a mano dello stesso campo (o dell'aggiunta, o del togliere: lo stesso giorno va bene); nome e scuola sarebbero quelli di un altro utente dell'elenco (anche di prima di una correzione a mano); una colonna degli orari di un utente letto con la versione 1 (si cambia dopo la prossima lettura del file); l'utente e' tolto a mano (prima rimetterlo), e' gia' tolto, oppure e' gia' nell'elenco (rimettere); per aggiungere, il profilo non e' quello dell'elenco, l'anno scolastico e' diverso, o manca `--anno-scolastico` per il primo utente di un committente. Il messaggio dice quale. Niente e' cambiato. | Correggere il comando o i campi. |
| K-ERR-052 | 2 | Contratto delle schede non valido | `kzero leggi-schede`: il contratto di `--contratto` non c'e' nel pacchetto, oppure e' di un committente diverso da quello del profilo delle schede. Niente e' stato letto. | Scrivere il contratto giusto (contratti.json). |
| K-ERR-053 | 2 | Scelta della validita' scritta male | `kzero leggi-schede`: `--validita` non e' `attivazione`, `presa-in-carico` o una data AAAA-MM-GG, oppure `--validita-scheda` non e' fatto di voci `Nr=valore` separate da ";" (con lo stesso Nr una volta sola). Niente e' stato letto. | Correggere il parametro. |
| K-ERR-054 | 2 | Scheda non presente nel registro | `kzero togli-scheda`: `--scheda` non e' il codice ne' l'ID di una scheda del registro (schede_servizi.json). | Scrivere il codice o l'ID giusto (kzero controlla, o l'uscita di kzero leggi-schede). |
| K-ERR-055 | 2 | Scheda da togliere non ammessa | `kzero togli-scheda`: l'ultima versione della scheda ha tolto altre versioni (si toglie solo con `--tutte`), oppure una sua corsa e' usata da un turno o da un blocco (il programma non toglie in silenzio quello che e' stato costruito sopra). Niente e' cambiato. | Togliere prima la corsa dal turno o dal blocco, o usare `--tutte`. |
| K-ERR-056 | 2 | Scheda della scelta non presente nel file | `kzero leggi-schede` (K-025): `--validita-scheda` nomina un Nr che non e' nel foglio delle schede del file (confrontato come i Nr del file, senza badare agli spazi intorno alla barra): una scelta con il Nr scritto male non si perde in silenzio (una scheda che non ha bisogno della scelta varrebbe dall'attivazione). Si dice prima della password; il messaggio dice i Nr. Niente e' stato letto. | Correggere il Nr (quello della colonna Nr del file) o togliere la voce. |
| K-ERR-057 | 2 | Punto dell'utente non ammesso | `kzero assegna-punto` o `kzero conferma-punti` (K-027): il punto non si puo' scrivere: l'utente non e' nel piano (fuori elenco o tolto a mano); la tratta non e' del profilo, non e' nei percorsi dell'utente o non e' di un'azienda del pacchetto; la scheda non c'e' nel registro (codice o ID), e' di un altro committente, di un contratto di un'altra azienda, del verso opposto, senza una versione in vigore il giorno `--dal`, non passa dal luogo (o non quella volta; con il luogo piu' volte la volta va scritta: il punto e' il passaggio) o non porta alla scuola dell'utente; due regole allo stesso luogo con giorni in comune; luoghi diversi (doppia tratta) senza il consenso, o il consenso senza una doppia tratta; per la conferma, una riga che non e' (piu') un candidato della proposta di quel giorno, o una doppia tratta (si scrive a mano, con il consenso). Il messaggio dice quale. Niente e' cambiato. | Correggere il punto, o scriverlo a mano (kzero assegna-punto). |
| K-ERR-058 | 2 | Periodo "non frequenta" non ammesso | `kzero non-frequenta` (K-027): l'utente non e' nel piano, la tratta non e' sua o non e' di un'azienda del pacchetto, il periodo finisce prima di cominciare o si sovrappone a un altro (per le stesse tratte); per chiudere (`--fino-al`), nessun periodo aperto; per togliere (`--togli`), nessun periodo che comincia il giorno `--dal`. Il messaggio dice quale. Niente e' cambiato. | Correggere il comando (per cambiare un periodo: prima chiuderlo o toglierlo). |
| K-ERR-059 | 2 | Limite dei posti non ammesso | `kzero limite-posti` (K-028): il limite non si puo' scrivere: il mezzo, il committente o la scheda non ci sono; nessuna scheda del committente e' di quel servizio; la scheda non ha una versione in vigore il giorno `--dal` (con `--fino-al`, quel giorno) o non ha quel giro; il limite e' sopra i posti del mezzo (a sedere e in piedi) del mezzo, o del mezzo della scheda di una versione che il periodo tocca; un altro limite per la stessa cosa vale in uno di quei giorni; per chiudere (`--fino-al`), nessun limite vale quel giorno; per togliere (`--togli`), nessun limite comincia il giorno `--dal`. Il messaggio dice quale. Niente e' cambiato. | Correggere il comando (per cambiare un limite: prima chiuderlo o toglierlo). |
| K-ERR-060 | 2 | Scelta sul giro non ammessa | `kzero scelta-giro` (K-028): la scelta non si puo' scrivere: la scheda non c'e', non ha una versione in vigore il giorno `--dal` o non ha quel giro; un'altra scelta per lo stesso giro vale in uno di quei giorni; "per ora salgono tutti" su un giro oltre i posti del mezzo in uno dei giorni, o senza il mezzo della scheda riconosciuto (non si puo' verificare); il mezzo della scelta non c'e', non e' dell'azienda del contratto (ne' in prestito a lei in tutti quei giorni), e' ipotetico, e' quello della scheda o non ha abbastanza posti per chi e' a bordo; per chiudere o togliere, nessuna scelta che vale quel giorno o che comincia il giorno `--dal`. Il messaggio dice quale. Niente e' cambiato. | Scegliere un'altra strada (oltre i posti del mezzo: un secondo giro o un mezzo piu' grande), o correggere il comando. |
