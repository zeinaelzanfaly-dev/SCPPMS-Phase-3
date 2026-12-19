#include "controllers/EnforcementController.h"
#include <cctype>
#include <string>
#include <optional>
#include "util/Text.h"

// Checks that text has a given shape: 'd' in the shape means a digit, any other character must
// match exactly. Example: shape "dddd-dd-dd" accepts "2026-12-17". Only used in this file.
static bool matchesShape(const std::string& text, const std::string& shape) {
    if (text.size() != shape.size()) {
        return false;
    }
    for (std::size_t i=0; i<shape.size(); ++i) {
        if (shape[i] == 'd') {
            if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
                return false;
            }
        } else if (text[i] != shape[i]) {
            return false;
        }
    }
    return true;
}

// True if the text is a real date "YYYY-MM-DD" (year 2000-2100, month 1-12, day valid for that month).
bool EnforcementController::isValidDate(const std::string& date) {
    if (!matchesShape(date, "dddd-dd-dd")) {
        return false;
    }
    
    int year = 0 , month = 0, day = 0;
    try {
    year = std::stoi(date.substr(0, 4));
    month = std::stoi(date.substr(5,2));
    day = std::stoi(date.substr(8,2));
    } catch (...) {
        return false;
    }
    
    if (!(year>=2000 && year<=2100 && month>=1 && month<=12 && day>=1)) {
        return false;
    }
    const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = 31;
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        maxDay = 30;
    } else if (month == 2) {
        maxDay = leap ? 29 : 28;
    }
    return day <= maxDay;
}

// True if the text is a real date and time "YYYY-MM-DD HH:MM" (hour 0-23, minute 0-59).
bool EnforcementController::isValidDateTime(const std::string& dateTime) {
    if(!matchesShape(dateTime, "dddd-dd-dd dd:dd")) {
        return false;
    }
    if (!isValidDate(dateTime.substr(0, 10))) {
        return false;
    }

    int hour = 0, minute = 0;
    try{
    hour = std::stoi(dateTime.substr(11, 2));
    minute = std::stoi(dateTime.substr(14, 2));
    } catch (...) {
        return false;
    }

    if (!(hour>=0 && hour<=23 && minute>=0 && minute<=59)) {
        return false;
    }
    return true;
}

// Largest violation id in the repository plus 1. Damaged records (id 0) are ignored
int EnforcementController::nextViolationId() const {
    int maxId = 0;
    for (const auto& violation:violations_.getAll()) {
        if (violation.getViolationId() > maxId) {
            maxId = violation.getViolationId();
        }
    }
    return maxId +1;
}

// Same for fines.
int EnforcementController::nextFineId() const {
    int maxId = 0;
    for (const auto& fine:fines_.getAll()) {
        if (fine.getFineId() > maxId) {
            maxId = fine.getFineId();
        }
    }
    return maxId + 1;
}

// Records a violation and creates its fine (FR7 + FR8). Returns what happened.
RecordResult EnforcementController::recordViolation(const User& officer, const std::string& plate, 
                                                ViolationType type, const std::string& location, 
                                                const std::string& dateTime, Fine& createdFine) {
    if (!officer.canRecordViolations()) {        // 1. Only users who may record violations (officers)
        return RecordResult::NotAuthorised;
    }
    if (plate.empty() || location.empty()) {     // 2. Plate and location must not be empty
        return RecordResult::MissingFields;
    }
    if (!isValidDateTime(dateTime)) {            // 3. The date and time must have the right format        
        return RecordResult::InvalidDateTime;
    }
    std::optional<Vehicle> vehicle;              // 4. The plate must belong to a registered vehicle
    for (const Vehicle& candidate : vehicles_.getAll()) {
        if (samePlate(candidate.getPlateNumber(), plate)) {   // case-insensitive, like registration
            vehicle = candidate;
            break;
        }
    }
    if (!vehicle) {
        return RecordResult::UnknownVehicle;
    }

    Violation violation(nextViolationId(), vehicle->getPlateNumber(), dateTime, location, type);  // 5. Save the violation
    violations_.add(violation);

    std::string issueDate = dateTime.substr(0, 10);
    Fine fine = Fine::calculate(nextFineId(), violation, vehicle->getOwnerId(), penalties_, issueDate);   // 6. Create the fine from the penalty table, linked to the vehicle's owner, and same it 
    fines_.add(fine);

    createdFine = fine;     // 7. Give the fine back to the caller
    return RecordResult::Success;
}

// Finds violations by plate and date range. Empty filters are ignored; bad dates give an empty list.
std::vector<Violation> EnforcementController::search(const std::string& plate, const std::string& from, const std::string& to) const {
    std::vector<Violation> result;
    if (!from.empty() && !isValidDate(from)) {
        return result;
    }
    if (!to.empty() && !isValidDate(to)) {
        return result;
    }
    if (!from.empty() && !to.empty() && from>to) {
        return result;
    }
    for (const Violation& violation : violations_.getAll()) {
        if (violation.getViolationId() == 0) {
            continue;
        }
        if (!plate.empty() && !samePlate(violation.getPlateNumber(), plate)) {
            continue;
        }
        std::string date = violation.getDateTime().substr(0, 10);
        if (!from.empty() && date<from) {
            continue;
        }
        if (!to.empty() && date>to) {
            continue;
        }
        result.push_back(violation);
    }
    return result;
}

// Only an administrator may change an amount; the table rejects invalid amounts.
PenaltyResult EnforcementController::setPenalty(const User& admin, ViolationType type, double amount) {
    if (admin.getRole() != UserRole::Administrator) {
        return PenaltyResult::NotAuthorised;
    }
    if (!penalties_.setAmount(type, amount)) {
        return PenaltyResult::InvalidAmount;
    }
    return PenaltyResult::Success;
}

// Collects the fines of one owner, skipping damaged records (id 0).
std::vector<Fine> EnforcementController::getFinesOf(int ownerId) const {
    std::vector<Fine> result;
    for (const Fine& fine : fines_.getAll()) {
        if (fine.getFineId() != 0 && fine.getOwnerId() == ownerId) {
            result.push_back(fine);
        }
    }
    return result;
}