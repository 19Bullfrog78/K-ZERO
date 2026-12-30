#pragma once
// K-Zero - la storia dei turni (K-047): di chi sono i giorni. Un turno ha delle versioni, ognuna con un elenco di periodi (domain_models.hpp, ShiftPeriod); cambiarne una da
// una data, correggere le sue date o toglierla sposta dei giorni da una versione all'altra, senza toccarne altri. I conti si fanno su insiemi di giorni, non sulle date scritte.

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"

namespace kzero {

class Index;

// Un insieme di giorni senza inizio ne' fine obbligati: da ogni giorno scritto in poi valgono certi giorni della settimana.
class DaySet {
public:
    static DaySet always();
    static DaySet none() { return DaySet(); }
    static DaySet of(const std::optional<Day>& from, const std::optional<Day>& to, const std::optional<Weekdays>& days = std::nullopt);
    static DaySet of(const std::vector<ShiftPeriod>& when);   // vuoto = sempre

    bool has(Day d) const;
    bool empty() const;
    DaySet operator|(const DaySet& o) const;
    DaySet operator&(const DaySet& o) const;
    DaySet operator-(const DaySet& o) const;
    bool operator==(const DaySet& o) const { return (*this - o).empty() && (o - *this).empty(); }

    // Il primo e l'ultimo giorno (vuoti: senza inizio, senza fine). L'insieme non e' vuoto.
    std::optional<Day> first() const;
    std::optional<Day> last() const;
    // Come si scrivono nel file: il minor numero di periodi, in ordine. Tutti i giorni = nessun periodo. L'insieme non e' vuoto (un elenco vuoto vuol dire "sempre").
    std::vector<ShiftPeriod> periods() const;

private:
    struct Run {               // [from, to] con i giorni della settimana; from o to estremi = senza inizio, senza fine
        Day from, to;
        std::uint8_t mask;
    };
    template <class F> static DaySet combine(const DaySet& a, const DaySet& b, F f);
    std::uint8_t at(Day d) const;
    std::vector<Run> runs() const;
    std::map<Day, std::uint8_t> from_;   // da quel giorno in poi (senza una chiave prima: nessun giorno)
};

// I giorni veri della versione: nei suoi periodi, nel suo calendario, prima della chiusura del turno. I calendari hanno sempre un inizio e una fine.
std::set<Day> shift_version_days(const Shift& s, const ShiftVersion& v, const Index& idx);

// Il numero della prossima versione: mai uno gia' dato, nemmeno a una versione tolta.
int next_shift_version(const Shift& s, const std::vector<RemovedShift>& removed);

// La versione a cui tornano i giorni di quella (nata_da); nullptr: nessuna.
ShiftVersion* shift_version_parent(Shift& s, const ShiftVersion& v);

// Toglie la versione: i suoi giorni tornano a quella da cui era nata, che diventa anche quella da cui sono nate le sue figlie.
void remove_shift_version(Shift& s, int number);

// K-CTR-257: quello che nessun comando puo' scrivere. Un problema solo per lo stesso fatto.
void check_shift_versions(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
