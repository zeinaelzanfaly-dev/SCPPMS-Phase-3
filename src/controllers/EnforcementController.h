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

enum class RecordResult {Success, NotAuthorised, MissingFields, InvalidDateTime, UnknownVehicle };
enum class PenaltyResult {Success, NotAuthorised, InvalidAmount };

class EnforcementController {
public:
    EnforcementController(IRepository<Violation>& violations, IRepository<Fine>& fines, IRepository<Vehicle>& vehicles, PenaltyTable& penalties): violations_(violations), fines_(fines), vehicles_(vehicles), penalties_(penalties) {}

    RecordResult recordViolation(const User& officer, const std::string& plate, ViolationType type, const std::string& location, const std::string& dateTime, Fine& createdFine);
    std::vector<Violation> search(const std::string& plate, const std::string& from, const std::string& to) const;
    PenaltyResult setPenalty(const User& admin, ViolationType type, double amount);
    std::vector<Fine> getFinesOf(int ownerId) const;
    static bool isValidDate(const std::string& date);
    static bool isValidDateTime(const std::string& dateTime);
private:
    IRepository<Violation>& violations_;
    IRepository<Fine>& fines_;
    IRepository<Vehicle>& vehicles_;
    PenaltyTable& penalties_;

    int nextViolationId() const;
    int nextFineId() const;
};


#endif // ENFORCEMENT_CONTROLLER_H