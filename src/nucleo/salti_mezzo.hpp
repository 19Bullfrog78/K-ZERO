#pragma once
// K-Zero - i salti del mezzo (K-047, K-CTR-256): dentro una giornata, un elemento del turno comincia dove il mezzo non e'. Si segue il MEZZO, non la persona: parte da dove comincia
// il primo turno che lo impegna, ogni elemento che lo usa lo porta dove finisce, e alla fine deve essere dove finisce l'ultimo turno. Una pausa, uno spostamento a piedi o con
// un'altra auto non lo muovono. Se quel giorno lo impegnano piu' turni la catena passa dall'uno all'altro, nell'ordine in cui lo prendono: il primo non deve riportarlo, il
// secondo lo prende dove l'ha lasciato il primo. Solo dentro lo stesso giorno: dove il mezzo ha passato la notte non si guarda.
// Il mezzo e' quello PREVISTO (assegnazione del giorno, turno, o l'abituale della persona prevista): mai un fatto che dipende dal tipo di servizio (K-014, K-017).

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "turni.hpp"

namespace kzero {

struct VehicleJump {
    enum class Kind { Inside, End, Handover };   // all'inizio o in mezzo al turno; alla fine; nel passaggio da un turno all'altro
    Kind kind = Kind::Inside;
    const Shift* shift = nullptr;             // il turno dell'elemento dopo (End: quello che finisce)
    const ShiftVersion* version = nullptr;
    const Shift* other = nullptr;             // Handover: il turno che ha lasciato il mezzo
    const ShiftItem* before = nullptr;        // l'elemento che ha lasciato il mezzo li' (nullptr: l'inizio del turno)
    const ShiftItem* after = nullptr;         // l'elemento che comincia altrove (nullptr: la fine del turno)
    Minutes before_start = 0, after_start = 0;
    Code from, to;                            // dov'e' il mezzo, dove dovrebbe essere
    // In linea d'aria, in metri; vuota se a un luogo mancano le coordinate, o se uno e' privato (la distanza direbbe dov'e' la casa).
    std::optional<double> metres;
    bool private_place = false;
    std::vector<Day> days;
};

// Si riempie un giorno alla volta, con il piano del giorno; un salto uguale in giorni diversi e' uno solo.
class VehicleJumps {
public:
    explicit VehicleJumps(const Index& idx) : idx_(idx) {}
    void day(const std::vector<ShiftDay>& plan);
    const std::vector<VehicleJump>& found() const { return out_; }   // nell'ordine in cui si sono trovati

private:
    void check(VehicleJump j, Day d);
    using Key = std::tuple<const ShiftItem*, const ShiftItem*, const ShiftVersion*, const Shift*>;
    const Index& idx_;
    std::map<Key, std::size_t> seen_;
    std::vector<VehicleJump> out_;
};

// Tutti i giorni del periodo del pacchetto.
std::vector<VehicleJump> vehicle_jumps(const Planner& plan);

// Il parametro "dopo" di K-CTR-256 quando il salto e' all'inizio del turno: prima non c'e' nessun elemento.
inline constexpr const char* kAtShiftStart = "dove comincia il turno";

// "la corsa C-LIN-549 (16:40)", "l'attivita' VUOTO delle 07:35": tutto comune.
std::string item_words(const ShiftItem& i, Minutes start);

}  // namespace kzero
