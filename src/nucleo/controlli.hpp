#pragma once
// K-Zero - controlli sul pacchetto dati.
// Ogni problema ha un tipo (Check), la posizione nei dati e i valori da mettere nel messaggio.
// Codici K-CTR, livello (errore o avviso) e testi dei messaggi stanno nel catalogo dell'API
// (src/api/controlli_catalogo.cpp e docs/controlli.md): qui non c'e' nessun testo da mostrare.

#include <cstddef>
#include <string>
#include <vector>

#include "domain_models.hpp"

namespace kzero {

enum class Check {
    // Forma dei file: li segnala chi legge i file (l'API), prima dei controlli sul contenuto.
    MissingManifest,
    UnreadableFile,
    InvalidJson,
    DuplicateKey,
    WrongSchema,
    UnsupportedVersion,
    SchemaViolation,
    UnknownFile,
    NotUtf8,
    FileTooBig,
    NotRegularFile,           // K-009: lettura blindata
    LinkOutsideFolder,
    DirectoryInsteadOfFile,
    // Cassaforte dei dati personali (K-010): li segnala chi legge il pacchetto e la cassaforte (l'API).
    VaultMissing,              // il manifesto dichiara la cassaforte, il file manca
    VaultUndeclared,           // c'e' il file della cassaforte, il manifesto non la dichiara
    VaultGenerationMismatch,   // cassaforte e file normali di chiusure diverse
    VaultValueOrphan,          // un valore della cassaforte non trova il suo elemento
    VaultValueConflict,        // un valore c'e' sia nella cassaforte sia in chiaro
    ClearPersonalData,         // dati personali o particolari in chiaro (senza "dati_inventati", o accanto a una cassaforte)
    RetentionExpired,          // data di conservazione passata
    // Password da cambiare (K-010 aggiunta 1): avvisi dell'apertura e dei comandi della cassaforte.
    KeysFromEnvelope,          // chi apre ha ricevuto chiavi nuove in una busta (un utente e' stato tolto)
    UserRemovedPasswords,      // dopo aver tolto un utente: le password che conosceva vanno cambiate
    PasswordWrittenByOther,    // password scritta da chi ha aggiunto l'utente o gliel'ha data
    // Testi comuni (K-018): li segnala l'API (src/api/testi_liberi.cpp), che conosce le classi degli schemi.
    NameInCommonText,          // il nome di una persona o di una casa dei dati in un testo comune
    HealthWordInCommonText,    // una parola sulla salute (elenchi delle norme e delle aziende) in un testo comune
    PlaceMaybeSensitive,       // un luogo pubblico non segnato sensibile con una parola sulla salute nel nome
    // Elenco utenti del committente (K-019, elenco.hpp): sui dati (kzero controlla) ...
    ListProfileInvalid,        // profilo di lettura scritto in modo ambiguo o incoerente
    ListInvalid,               // elenco incoerente con il suo profilo (tratte, periodi, committente, anno)
    ListUserCodeClash,         // codice di un utente dell'elenco usato anche da un altro elemento del pacchetto
    ListHomonymsInList,        // due utenti con lo stesso nome nella stessa scuola nello stesso elenco
    ListOutboundWithoutReturn, // un giorno con l'andata e senza ritorno, in tutto o in parte dell'anno
    ListTimesOverlap,          // due voci dello stesso giorno e della stessa tratta con date che si sovrappongono e ore diverse
    ListDateOutsideSchoolYear, // date di un orario fuori dall'anno della scuola (i suoi orari)
    ListUnlockNotNeeded,       // sblocco di un utente attivo, o di una tratta che l'utente non ha
    ListUserOutOfList,         // utente non piu' nell'elenco del committente, tenuto per uno sblocco
    // K-020: lo stato delle modifiche a mano che resta nell'elenco (anche in kzero controlla).
    ListManualPending,         // campo cambiato a mano, non ancora confermato dal file (variante 1: rimesso nell'elenco a mano)
    ListAddedByHand,           // utente aggiunto a mano, non ancora portato da un file
    ListRemovedByHand,         // utente tolto a mano: mai nel piano, se ne va alla prima lettura completa senza di lui
    // ... e sulle righe del file letto (kzero leggi-elenco).
    ListRowUnreadable,         // riga illeggibile (RowFault): non si applica
    ListRowHomonyms,           // righe con lo stesso nome nella stessa scuola: ferme
    ListMaybeSameUser,         // un uscito e un nuovo con la stessa casa: forse e' lo stesso, scritto diverso
    ListExitsNotApplied,       // elenco completo con righe illeggibili: le uscite non si applicano
    ListStopNotRecognized,     // fermata indicata che non e' un luogo del pacchetto: resta il testo
    // K-020: le modifiche a mano alla lettura del file (solo kzero leggi-elenco).
    ListFileNotUpdated,        // il file ha il valore di prima: non e' ancora aggiornato, resta il valore a mano
    ListFileNewerValue,        // il file ha un terzo valore: vince il file (variante 1: colonna che il profilo non ha piu')
    ListAddedNowInFile,        // utente aggiunto a mano, ora nel file: vale il file, un campo diverso
    ListRemovedStillInFile,    // utente tolto a mano che il file ha ancora: resta fuori
    // Schede dei servizi (K-021, schede.hpp): sulle schede lette (solo kzero leggi-schede) ...
    CardUnreadable,            // scheda che non si legge (CardFault): ferma
    CardRowWithoutCard,        // riga del foglio delle fermate o delle date senza la sua scheda
    CardChoiceMissing,         // attivazione prima della presa in carico, senza una scelta: ferma
    CardTotalDaysDiffer,       // Tot Giorni diverso dai giorni del calendario nel periodo
    CardListedDateOutside,     // date elencate fuori dai giorni segnati o dai giorni del calendario di base
    CardNewOrChangeOdd,        // "Scheda nuova" con un ID gia' nel registro, o "Modifica" con un ID mai visto
    CardEndedBeforeTaken,      // la scheda finisce prima della presa in carico
    CardNrChanged,             // lo stesso ID con un Nr diverso
    CardChosenBeforeTaken,     // versione nuova con la data scelta prima della presa in carico: giornate che cambiano
    // ... e sul registro (anche kzero controlla).
    CardServiceOverlap,        // schede dello stesso servizio con periodi che si sovrappongono
    CardElementChanged,        // servizio, gruppo, corsa o calendario di una scheda non piu' quelli della scheda (o mancanti)
    CardEscortMissing,         // corsa di una scheda con qualcuno a bordo senza l'accompagnatore, dove il regolamento lo chiede
    CardTripPartKmUnknown,     // pezzo di una corsa di una scheda in un turno: i km del pezzo non si sanno
    CardProfileInvalid,        // profilo delle schede ambiguo (una parola per due cose)
    CardRegisterInvalid,       // registro incoerente (ID doppio, versioni fuori ordine)
    // K-022: la domanda di un gruppo.
    DemandSamePlaceTwice,      // lo stesso luogo due volte nella domanda di un gruppo: il confronto con le corse non e' affidabile
    CardEndsAtTransfer,        // K-023: una scheda finisce (o comincia) a un punto di trasbordo senza la riga della sua scuola
    CardDisabledMismatch,      // K-024: il numero dei disabili di una scheda non torna con il tipo del servizio
    CardProfileOldVersion,     // K-024: profilo delle schede alla versione 1 o 2 (il tipo e' un dato comune)
    CardSameAsOlderVersion,    // K-025: scheda uguale a una versione di prima, non all'ultima (solo kzero leggi-schede)
    CardVehicleNotRecognized,  // K-026: il mezzo della scheda non riconosciuto dalla targa, o con un prestito che non copre i giorni
    // K-027: i punti degli utenti dell'elenco e il confronto con le schede (punti.hpp).
    PointsCountsDiffer,        // numeri della scheda diversi dagli assegnati (una per versione; variante 1: la scuola di scarico)
    PointsPassageEmpty,        // passaggio con salite (andata) o discese (ritorno) sulla scheda e nessun assegnato
    PointsMissing,             // utente con diritto senza un punto nei giorni in cui viaggia ("grave": ha diritto)
    PointsNotValid,            // punto che non vale quel giorno: passaggio che la versione non ha, scheda che non gira, non nel registro
    PointsPassageChanged,      // il luogo del punto c'e' un numero diverso di volte rispetto alla versione confermata: mai riagganciato
    PointsSuspendedNoUnlock,   // sospeso con un punto, senza uno sblocco quel giorno: non contato
    PointsDoubleNoConsent,     // doppia tratta (luoghi diversi) senza il consenso del committente
    PointsInconsistent,        // punto incoerente con l'utente o la tratta (committente, ditta, verso, scuola, coincidenza)
    PointsDaysUnknown,         // i giorni in cui l'utente viaggia non si sanno (senza orari; senza i giorni di scuola)
    StreetTableInvalid,        // stradario incoerente (errore)
    // K-028: i posti liberi per giro (posti.hpp).
    SeatsGiriOdd,              // giri della scheda: numeri che non tornano (un giro solo), giro senza scuola
    SeatsNotComputable,        // posti non calcolabili: mezzo della scheda non scritto, non riconosciuto, non piu' nel pacchetto
    SeatsMaybeIncomplete,      // a bordo forse incompleto: altre schede sovrapposte senza mezzo riconosciuto
    SeatsToDecide,             // attivi oltre il limite dell'azienda, entro i posti del mezzo: da decidere (o deciso)
    SeatsSerious,              // oltre i posti del mezzo: grave (o deciso; "salgono tutti" non vale)
    SeatsExtraOverLimit,       // sbloccati o doppie oltre il limite: salgono solo sugli avanzi (o deciso)
    GiriDataInvalid,           // limiti e scelte di giri.json incoerenti (errore)
    GiriRefNotValid,           // limite o scelta di un giro che in una versione non vale (giri diversi, scheda che non c'e')
    SeatsWheelchairs,          // scheda attrezzata: i posti persi per le carrozzine non sono contati (particolare)
    SeatsCoincidence,          // coincidenza (K-023): chi arriva non e' contato sulla scheda che prosegue
    // Schede della ditta (K-029).
    CompanyCardsToDecide,      // due schede legate negli stessi giorni: da decidere (K-CTR-201)
    CompanyCardsInvalid,       // schede_ditta.json incoerente (K-CTR-202)
    CompanyCardMaybeLink,      // copia accettata senza legame negli stessi giorni del suo originale (K-CTR-203)
    CompanyCardLinkVoid,       // legame con una scheda del committente che non c'e' piu' (K-CTR-204)
    // Schede persona (K-031, schede_persona.hpp).
    PersonCardRowStopped,      // riga del file che non si legge (K-CTR-205, solo lettura)
    PersonCardExpired,         // scheda che finisce prima del periodo, senza un'altra che continua (K-CTR-206)
    PersonTripsUndecided,      // viaggi da decidere (K-CTR-207)
    PersonTimesProvisional,    // viaggi nostri con l'orario provvisorio (K-CTR-208)
    PersonClientChanged,       // il committente ha cambiato orario o ditte dopo la scelta (K-CTR-209)
    PersonMaybeSame,           // stessa persona? (K-CTR-210)
    PersonDeliveryEnding,      // eccezione di consegna che finisce prima del periodo (K-CTR-211, particolare)
    PersonCardNoOurs,          // scheda senza nessun viaggio nostro (K-CTR-212)
    PersonSideUnrecognized,    // partenza o arrivo rimasti testo (K-CTR-213, solo lettura)
    PersonCardsInvalid,        // schede_persona.json incoerente (K-CTR-214)
    PersonNameDiffers,         // il nome sulla scheda e' diverso da quello della persona (K-CTR-215, solo lettura)
    PersonManualKept,          // modifica a mano e file (K-CTR-216, solo lettura)
    PersonChoiceVoid,          // scelta su un viaggio che la scheda non ha piu' (K-CTR-217)
    PersonProfileInvalid,      // profilo delle schede persona incoerente (K-CTR-218)
    // Finestre dei centri e calendario delle schede persona (K-032, finestre.hpp).
    WindowOutsideHard,         // orario fuori dal bordo duro (K-CTR-219)
    WindowCompanyOutsideRule,  // orario della ditta fuori dalla regola senza deroga (K-CTR-220, particolare)
    WindowClientOutsideRule,   // orario provvisorio del committente fuori dalla regola (K-CTR-221)
    WindowDerogationUseless,   // deroga che non serve o che esce dal bordo duro (K-CTR-222, particolare)
    WindowCompanyInvalid,      // bordo della ditta che non torna (K-CTR-223)
    WindowRuleMissing,         // regola mancante (K-CTR-224)
    WindowUncheckable,         // finestra non controllabile (K-CTR-225)
    WindowCalendarMissing,     // calendario del centro che manca o non copre (K-CTR-226)
    WindowSuspensionDouble,    // sospensione per luogo doppione del calendario (K-CTR-227)
    WindowCenterTimesInvalid,  // orari del centro oltre il bordo duro (K-CTR-228)
    WindowRuleRepeated,        // tipo di centro ripetuto in finestra_centri (K-CTR-229)
    // Casa e punto della persona (K-033, case_persona.hpp).
    PersonWithoutHome,         // persona senza casa nei viaggi del periodo (K-CTR-230)
    HomeToComplete,            // casa o punto privato da completare (K-CTR-231)
    HomeAddressDiffers,        // indirizzo della scheda diverso da quello della casa (K-CTR-232)
    BoardingDocumentMissing,   // salita fuori casa senza l'ok della famiglia (K-CTR-233, particolare)
    BoardingDocumentRequired,  // salita fuori casa senza il documento obbligatorio (K-CTR-234, particolare)
    BoardingRuleMissing,       // regola della salita fuori casa mancante (K-CTR-235)
    DeliveryNeverValid,        // eccezione alla consegna che non vale mai o finita per un cambio di casa (K-CTR-236, particolare)
    PersonUnionConflict,       // persone unite con case o punti diversi (K-CTR-237)
    // Il legame persona -> scheda servizio (K-034, legami_persona.hpp).
    LinkNotValid,              // il legame non vale quel giorno, in un giorno in cui la persona viaggia con noi (K-CTR-238)
    LinkPassageChanged,        // il passaggio del legame non si riconosce nella versione in vigore: mai riagganciato (K-CTR-239)
    LinkMissing,               // viaggio della nostra ditta senza legame ("grave": la persona ha diritto; K-CTR-240)
    LinkToComplete,            // legame fino a un punto di trasbordo: da completare (K-CTR-241)
    LinkEscortMissing,         // la scheda persona vuole l'accompagnatore, la scheda servizio non l'ha sui suoi tratti (K-CTR-242, particolare)
    LinkMaybeSameHome,         // forse la stessa casa con due codici (K-CTR-243)
    LinkTwoLinks,              // due legami validi diversi della stessa persona nello stesso giorno e verso: da decidere (K-CTR-244)
    LinkTimeDifferent,         // l'ora della scheda servizio del legame diversa dall'orario della ditta (K-CTR-245, K-037)
    // La catena A -> B dei legami (K-038).
    LinkChainBBeforeA,         // la scheda B passa dal trasbordo prima della scheda A (K-CTR-246)
    LinkChainVerbal,           // catena scritta su un trasbordo autorizzato solo a voce: manca il documento (K-CTR-247)
    LinkChainWaitOver,         // la persona aspetta sulla scheda B oltre il massimo del committente o della ditta (K-CTR-248, K-041)
    DisabledCountMismatch,     // il numero dei disabili della scheda servizio non torna con le schede utente legate (K-CTR-249, K-043)
    // Accesso ai luoghi (K-044, limiti_luoghi.hpp): il mezzo di una versione di scheda servizio contro i limiti di un luogo delle sue righe.
    VehicleOverPlaceLimits,    // non passa, o non si sa se passa (una misura del mezzo non scritta)
    // Linee (K-045, linee.hpp): il registro delle linee (linee.json).
    LineElementChanged,           // un elemento di una linea diverso dal registro, o mancante (K-CTR-251)
    LineVersionWithoutDays,       // una versione tutta dentro il periodo del pacchetto senza nessun giorno (K-CTR-252)
    LineVersionOutsideContract,   // una versione che vale fuori dalle date del contratto (K-CTR-253)
    LineRegisterInvalid,          // il registro cambiato a mano: versioni, pezzi, linee, lotti, fine, codici; dal K-046 i cambi temporanei (K-CTR-254)
    LineTemporaryOpen,            // una deviazione o un'interruzione senza la fine (K-CTR-255, K-046)
    ShiftVehicleJump,             // il mezzo non e' dove comincia l'elemento dopo, o il turno dopo (K-CTR-256, K-047)
    CancelledOverlap,             // mentre una corsa e' annullata il suo posto e' occupato: se torna, chi la fa (o il mezzo) non c'e' (K-CTR-259, K-048)
    LineUnconfirmed,              // un'interruzione senza la conferma scritta (K-CTR-258, K-048)
    LineToReorganize,             // la corsa si deve fare, ma rimetterla in quei giorni darebbe un errore (K-CTR-260, K-048)
    ShiftConditionInvalid,        // "vale con" o "non vale con" una corsa che non c'entra con quella versione del turno (K-CTR-261, K-049)
    ShiftVersionsInvalid,         // la storia di un turno cambiata a mano: giorni di due versioni, periodi, numeri, serve_a (K-CTR-257, K-047)
    // Turni (K-008): errori.
    ShiftPartInvalid,
    ShiftItemsOrder,
    ShiftVehicleInconsistent,
    RotationMalformed,
    AssignmentOnDayWithoutShift,
    ShiftAtShelterNever,
    PeriodTooLongForShifts,
    TripPartsGap,
    TripInTwoShifts,
    PersonOverlap,
    VehicleOverlap,
    RotationTwoPersons,
    TwoAssignmentsSameShift,
    DayAssignmentAgainstFact,
    DriverWithoutLicence,
    VehicleWithoutUseForService,
    PairingFixedViolated,
    PersonWithoutCompetence,
    VehicleAgainstConstraint,
    OtherCompanyWithoutLoan,
    BlockedTripOtherVehicle,
    IncompatibleBlocks,
    PersonRoleMismatch,
    // Turni (K-008): avvisi.
    ShiftUncovered,
    RecurringShiftPersonFact,
    RecurringShiftVehicleFact,
    TripWithoutShift,
    PreferenceNotRespected,
    PairingNotRespected,
    ShiftVehicleToAssign,
    PersonWithoutShifts,
    VehicleNeverUsed,
    EscortWithoutPerson,
    EscortProviderDiffers,
    // Orari di lavoro (K-011): avvisi sui dati e sul piano.
    TimeCategoryMissing,          // tipi di attivita' senza categoria di tempo, soste non scritte non definite (versione 1)
    RegimeUndeterminable,         // corsa senza km o turno senza mezzo: non si sa se vale un regime
    ClockChangeCrossed,           // un turno attraversa il cambio dell'ora
    PartialVerification,          // una regola si verifica solo in parte (finestre fuori dal periodo del pacchetto)
    ReturnStopBelowCountedStops,  // fermo minimo del rientro sotto le soste che il regime conta come lavoro
    ChoiceLooserThanLaw,          // scelta dell'azienda o della persona piu' larga della legge
    EmployeeWithoutLaw,           // un dipendente lavora in giorni senza nessuna legge sugli orari nei dati
    UntreatedLawCase,             // un caso della legge che il programma non tratta (es. multipresenza)
    DaysNearLimit,                // giornate di lavoro vicine al limite (es. rapporto a chiamata)
    // Orari di lavoro (K-011): violazioni (errori del piano, non dei dati: non bloccano kzero giornata e kzero ore).
    LawWorkViolated,              // lavoro: errore (legge o contratto collettivo, lettura certa)
    LawWorkToConfirm,             // lavoro: avviso da confermare
    LawOvertime,                  // straordinario: avviso
    LawDrivingViolated,
    LawDrivingToConfirm,
    LawDailyRestViolated,
    LawDailyRestToConfirm,
    LawWeeklyRestViolated,
    LawWeeklyRestToConfirm,
    ContractHoursExceeded,        // ore massime del contratto della persona
    ContractHoursToConfirm,
    ChoiceLimitViolated,          // limite rigido dell'azienda o della persona su un turno ricorrente
    ChoiceNotRespected,           // preferenza, o limite su un'assegnazione del singolo giorno
    ReturnNotJustifiedLimit,      // rientro non giustificato, chiave rigida su un turno ricorrente
    ReturnNotJustified,           // rientro non giustificato: avviso
    ReturnNotJudged,              // rientro non giudicato: servono le distanze o i km
    WorkRuleIncoherent,           // regola sugli orari scritta in modo incoerente (dato)
    // Modo delle corse: OUT o tachigrafo (K-011 aggiunta 1).
    ChosenRegimeLimit,            // regola del regime seguito per scelta (tachigrafo), limite rigido su un turno ricorrente
    ChosenRegimeNotRespected,     // ... preferenza, assegnazione del singolo giorno, o solo con la lettura prudente
    ModeForced,                   // forzatura dell'azienda: OUT dove la legge, con i dati scritti, vuole il regime (sempre visibile)
    ModeForcedRisk,               // rischio della forzatura: le violazioni della legge come la calcolano i dati
    ModeDeclared,                 // dichiarazione dell'azienda: servizio o corsa esclusi dove la legge e' da confermare
    ModeOutNotValid,              // OUT dove la legge vuole il regime, senza forzatura: vale la legge
    ModeMixed,                    // corsa con servizi di tipi (o servizi) con scelte diverse: decide l'impostazione
    ModeForcedUseless,            // forzatura che non cambia niente nel periodo del pacchetto (K-011 aggiunta 2)
    ModeDeclaredUseless,          // dichiarazione che non cambia niente nel periodo del pacchetto (K-011 aggiunta 2)
    // Contenuto: errori.
    DuplicateCode,
    UnknownReference,
    WrongPlaceType,
    InvertedPeriod,
    DateOutsideCalendar,
    ContradictoryDate,
    CalendarWithoutDays,
    CalendarCycle,
    TimeGoesBack,
    AmbiguousStop,
    NumbersOnlyPersonalData,
    NegativeOnBoard,
    WaitOutsideRegulation,
    MaxSeatsBelowMin,
    TransferNotAuthorized,
    TransferHalfMissing,
    TransferLateReceiver,
    TransferHalvesDiffer,
    TransferReceiverLeaves,
    ConnectionWaitArrival,
    ConnectionGuaranteeDeparture,
    ConnectionNotOnTrip,
    CountsDifferFromPassengers,
    LotServiceOtherContract,
    ServiceInTwoLots,
    GroupNotOnTripServices,
    AssistantNotRequested,
    CalendarCombinationCycle,
    // Contenuto: avvisi (K-008).
    ExpiresInPeriod,
    VehicleWithoutUse,
    CompanyWithoutNorms,
    // Contenuto: avvisi.
    PlaceWithoutCoordinates,
    DwellTimesUndefined,
    MaxRideUndefined,
    StopNeverUsed,
    ServiceWithoutTrips,
    TripWithoutService,
    GroupWithoutPassengers,
    DemandDiffersFromTrips,
    TransferVerbalOnly,
    VehicleWithoutCosts,
    CompanyWithoutVehicles,
    ContractWithoutRegulation,
};

// Tipi di elemento del pacchetto: per i riferimenti nei messaggi.
enum class Element {
    Company, Place, Segment, Regulation, Calendar, School, Client, Contract, Lot, Service, Group, Passenger, Trip,
    Vehicle, Depot, Transfer, Holidays,
    // K-008
    Norms, CompanySettings, Licence, VehicleUse, ActivityType, AbsenceType, StopType, Competence, Person,
    Shift, Rotation, FixedAssignment, Block,
    // K-011
    Regime, WorkRule,
    // K-019
    ReadingProfile, ClientList, ListUser,
    // K-021
    CardProfile, ServiceCard,
    // K-024
    CardTypeRule,
    // K-045
    Line, LineTrip, LineLot,
    // K-048
    Notice, NoticeTrip,
};

// Un valore da mettere nel messaggio, al posto di {nome}.
struct Param {
    enum class Kind {
        Text,       // testo dei dati o codice di un valore del formato (es. "fermata")
        Number,     // numero intero
        Decimal,    // numero con decimali (es. km)
        Time,       // orario: minuti dalla mezzanotte
        Date,       // data
        Ref,        // un elemento: codice, e il nome se le classi dei dati lo permettono
        Elements,   // il nome di un tipo di elemento (es. "luoghi")
        Days,       // i giorni in cui succede il problema (i problemi uguali di molti giorni si raggruppano)
        Duration,   // durata in minuti (K-011): "4 ore e 30 minuti"
        Reasons,    // motivi di un avviso "da confermare" (K-011): codici separati da virgole, che il catalogo scrive in
                    // italiano filtrando ognuno secondo la sua classe (es. il rapporto e' personale, il tipo di servizio
                    // particolare)
        AccessLimits,   // i limiti di un luogo che un mezzo non rispetta (K-044): codici e numeri in un testo solo (limits_text in
                        // limiti_luoghi.hpp), che il catalogo scrive in italiano. Tutto comune.
    };
    // Classe del valore (docs/formato-dati.md). Un valore personale o particolare compare nel messaggio solo con
    // il parametro che lo permette (--includi-dati-personali, --includi-dati-particolari); altrimenti al suo posto
    // va hidden (es. la stessa frase senza il valore), o "riservato" se hidden e' vuoto.
    enum class Sensitivity { Common, Personal, Particular };

    std::string name;
    Kind kind = Kind::Text;
    std::string text;      // Text; codice per Ref
    long long number = 0;  // Number, Time, Date
    double decimal = 0.0;  // Decimal
    Element element = Element::Place;   // Ref, Elements
    Sensitivity sensitivity = Sensitivity::Common;
    std::string hidden;
    std::vector<Day> days;   // Days: in ordine, senza ripetizioni
};

Param text_param(std::string name, std::string value);
Param number_param(std::string name, long long value);
Param decimal_param(std::string name, double value);
Param time_param(std::string name, Minutes value);
Param date_param(std::string name, Day value);
Param ref_param(std::string name, Element element, std::string code);
Param elements_param(std::string name, Element element);
Param days_param(std::string name, Day day);
Param duration_param(std::string name, long long minutes);
Param reasons_param(std::string name, std::vector<std::string> codes);

struct Problem {
    Check check;
    int variant = 0;   // forma del messaggio, quando lo stesso problema si presenta in modi diversi
    Source where;
    std::vector<Param> params;
    // K-013: il problema dipende dal tipo di servizio delle corse (orari di lavoro: un regime che dipende dal tipo, il lavoro
    // contato da quei regimi). Che ci sia, e il suo messaggio, rivelano allora un dato particolare: il catalogo dell'API dice
    // per quali controlli puo' succedere.
    bool by_service_kind = false;
    // K-017: il problema dipende da un risultato del piano dei turni non verificato (il tipo di un servizio non e' noto a chi non
    // puo' leggerlo: turni.hpp, ShiftDay). Per quell'utente non si mostra: si conta soltanto, tra i non verificati. Con tutti i
    // tipi noti mai.
    bool unverified = false;
};

// K-043: l'elenco dei controlli che una funzione puo' dare sta accanto alla funzione (es. kSeatsReportChecks in posti.hpp), e il punto dove
// nasce ogni suo problema lo verifica alla compilazione (has_check in uno static_assert). Serve alle uscite per la riga fissa "non verificato"
// (src/api/problemi_mostrati.hpp), mai per filtrare i problemi.
template <std::size_t N>
constexpr bool has_check(const Check (&checks)[N], Check c) {
    for (const Check x : checks)
        if (x == c) return true;
    return false;
}

// Controlli sul contenuto del pacchetto (dati gia' conformi agli schemi). Ordine dei problemi: quello dei dati.
// I problemi uguali che succedono in giorni diversi (stesso controllo, stesso punto, stessi valori) diventano uno
// solo, con tutti i giorni.
struct HoursRequest;   // orari.hpp
struct HoursReport;

// Con request e report (kzero ore, K-011) riempie anche il resoconto degli orari, nella stessa passata.
std::vector<Problem> check_package(const Package& p, const HoursRequest* request = nullptr, HoursReport* report = nullptr);

class PlanCollector;   // orari.hpp

// Controlli sui turni, giorno per giorno (controlli_turni.cpp): aggiunge i problemi a out. Con collector raccoglie anche le
// giornate delle persone per i controlli sugli orari (K-011), nella stessa passata sul periodo.
void check_shifts(const Package& p, std::vector<Problem>& out, PlanCollector* collector = nullptr);

// Raggruppa i problemi uguali di giorni diversi in uno solo (il primo, con tutti i giorni).
std::vector<Problem> group_by_days(std::vector<Problem> problems);

}  // namespace kzero
