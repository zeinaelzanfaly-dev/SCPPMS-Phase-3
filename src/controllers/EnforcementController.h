#ifndef ENFORCEMENT_CONTROLLER_H
#define ENFORCEMENT_CONTROLLER_H

#include <string>
#include <vector>
#include "models/Enums.h"
#include "models/Fine.h"
#include "models/PenaltyTable.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "models/Violation.h"
#include "repositories/IRepository.h"

// Results of recordViolation. The view turns each one into a message.
enum class RecordResult {Success, NotAuthorised, MissingFields, InvalidDateTime, UnknownVehicle };
// Results of setPenalty.
enum class PenaltyResult {Success, NotAuthorised, InvalidAmount };

// EnforcementController: the logic for FR7 (violations) and FR8 (fines and penalties).
// It checks the rules, saves through the repositories and returns a result. It never prints
// or reads input; the view does that.

class EnforcementController {
public:

    // Receives the storage and the penalty table by reference, so it uses the same ones
    // that main.cpp created.   
    EnforcementController(IRepository<Violation>& violations, IRepository<Fine>& fines, IRepository<Vehicle>& vehicles, PenaltyTable& penalties): violations_(violations), fines_(fines), vehicles_(vehicles), penalties_(penalties) {}

    // Officer records a violation: checks permission, fields, date and plate, saves the
    // violation, creates and saves its fine, and returns the fine in createdFine.
    RecordResult recordViolation(const User& officer, const std::string& plate, ViolationType type, const std::string& location, const std::string& dateTime, Fine& createdFine);

    // Finds violations. An empty plate, from or to means "do not filter on it".
    // Invalid dates give an empty list.
    std::vector<Violation> search(const std::string& plate, const std::string& from, const std::string& to) const;

    // Administrator changes the fine amount for a violation type.
    PenaltyResult setPenalty(const User& admin, ViolationType type, double amount);

    // All fines that belong to one owner.
    std::vector<Fine> getFinesOf(int ownerId) const;

    // Date checks the view can use before calling the controller. 
    static bool isValidDate(const std::string& date);
    static bool isValidDateTime(const std::string& dateTime);
private:
    IRepository<Violation>& violations_;    // stored violations
    IRepository<Fine>& fines_;              // stored fines
    IRepository<Vehicle>& vehicles_;        // used to find the owner of a plate
    PenaltyTable& penalties_;               // find amount for each violation type

    // Next unused ids: the largest existing id plus 1.
    int nextViolationId() const;
    int nextFineId() const;
};


#endif // ENFORCEMENT_CONTROLLER_H