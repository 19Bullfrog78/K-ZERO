// K-Zero API - perche' un turno e' scoperto o senza mezzo (vedi motivi_turni.hpp).
#include "motivi_turni.hpp"

#include "riservatezza.hpp"

namespace kzero::api::motivi {

Motivo motivo_dei_turni(const Lettura& lettura, const Visibilita& visibilita) {
    return !motivo_dei_turni_riservato(lettura.pacchetto, visibilita) ? Motivo::Visibile : lettura.leggibili.particolari ? Motivo::Riservato : Motivo::NonVerificato;
}

std::string senza_motivo(Motivo m) {
    switch (m) {
        case Motivo::Riservato: return "il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari)";
        case Motivo::NonVerificato: return "il motivo non e' verificato (servono i dati particolari, che l'utente non puo' aprire)";
        case Motivo::Visibile: break;
    }
    return "";
}

std::string rif_persona(const kzero::Person& x, bool personali) { return x.name.empty() || !personali ? x.code : x.code + " (" + x.name + ")"; }
std::string rif_mezzo(const kzero::Vehicle& v) { return v.code + " (" + v.plate + ")"; }

std::string perche_scoperto(const kzero::ShiftDay& sd, Motivo m, bool personali) {
    using P = kzero::PersonImpediment;
    if (!sd.planned) return "nessuna rotazione, servizio fisso o assegnazione del singolo giorno lo assegna a una persona";
    const std::string persona = rif_persona(*sd.planned, personali), chi = "la persona prevista " + persona;
    if (sd.person_impediment == P::None) return chi + " non fa il turno";
    if (m != Motivo::Visibile) return chi + " non puo' farlo; " + senza_motivo(m);
    if (sd.person_impediment == P::LoanNotValid) return "il prestito della persona prevista " + persona + " all'azienda " + sd.shift->company.code + " non vale quel giorno";
    if (!personali) return chi + " non puo' farlo (dati personali: riservati)";
    switch (sd.person_impediment) {
        case P::Absent: return chi + " e' assente (" + sd.absence->type.code + ")";
        case P::OutsideAvailability: return chi + " non e' disponibile in quegli orari";
        case P::LicenceExpired: return "l'abilitazione " + sd.licence->type.code + " della persona prevista " + persona + " e' scaduta";
        case P::AuthorizationExpired: return "l'autorizzazione del committente " + sd.authorization->client.code + " della persona prevista " + persona + " e' scaduta";
        case P::LoanNotValid:
        case P::None: break;
    }
    return chi + " non puo' farlo";
}

std::string perche_senza_mezzo(const kzero::ShiftDay& sd, Motivo m, bool personali) {
    using V = kzero::VehicleImpediment;
    if (sd.vehicle_impediment != V::None) {
        const std::string mezzo = rif_mezzo(*sd.planned_vehicle);
        if (m != Motivo::Visibile) return "il mezzo previsto " + mezzo + " non puo' farlo; " + senza_motivo(m);
        switch (sd.vehicle_impediment) {
            case V::Stopped: return "il mezzo " + mezzo + " e' in fermo (" + sd.stop->type.code + ")";
            case V::UseNotAuthorized: return "l'autorizzazione del mezzo " + mezzo + " all'uso " + sd.use_authorization->use.code + " (distrazione) non vale quel giorno";
            case V::LoanNotValid: return "il prestito del mezzo " + mezzo + " all'azienda " + sd.shift->company.code + " non vale quel giorno";
            case V::None: break;
        }
    }
    switch (sd.version->vehicle_mode) {
        case kzero::ShiftVehicleMode::ToAssign: return "il mezzo e' da assegnare e nessuna assegnazione del singolo giorno gliene da' uno";
        case kzero::ShiftVehicleMode::Usual:
            if (!sd.person) return "il turno usa il mezzo abituale di chi lo fa, ma e' scoperto";
            return "il turno usa il mezzo abituale di chi lo fa, ma " + rif_persona(*sd.person, personali) + " non ne ha uno";
        default: break;
    }
    return "nessun mezzo";
}

}  // namespace kzero::api::motivi
