#include "controllers/PermitController.h"

#include <limits>
#include <optional>

#include "util/Date.h"
#include "util/Text.h"

PermitController::PermitController(IRepository<ParkingPermit>& permits,
                                   IRepository<Vehicle>& vehicles)
    : permits_(permits), vehicles_(vehicles) {}

SubmitResult PermitController::submitApplication(const User& applicant,
                                                 const std::string& plate,
                                                 const std::string& permitType) {
    std::string cleanPlate = cleanText(plate);
    std::string type = trim(permitType);

    if (cleanPlate.empty() || type.empty()) {
        return SubmitResult::MissingFields;
    }
    if (!ParkingPermit::isValidPermitType(type)) {
        return SubmitResult::InvalidType;
    }

    // The vehicle must exist and belong to the applicant.
    bool vehicleFound = false;
    int vehicleOwnerId = 0;
    for (const Vehicle& vehicle : vehicles_.getAll()) {
        if (samePlate(vehicle.getPlateNumber(), cleanPlate)) {
            vehicleFound = true;
            vehicleOwnerId = vehicle.getOwnerId();
            cleanPlate = vehicle.getPlateNumber();  // store the plate exactly as registered
            break;
        }
    }
    if (!vehicleFound) {
        return SubmitResult::UnknownVehicle;
    }
    if (vehicleOwnerId != applicant.getUserId()) {
        return SubmitResult::NotOwner;
    }

    // One open permit per plate. Rejected and expired permits do not count.
    std::string today = todayString();
    for (const ParkingPermit& existing : permits_.getAll()) {
        if (!samePlate(existing.getPlateNumber(), cleanPlate)) {
            continue;
        }
        PermitStatus status = existing.getStatus();
        bool stillOpen = status == PermitStatus::PendingReview ||
                         status == PermitStatus::Suspended ||
                         (status == PermitStatus::Active && !existing.isExpired(today));
        if (stillOpen) {
            return SubmitResult::DuplicatePermit;
        }
    }

    std::string expiryDate = addMonths(today, ParkingPermit::monthsForType(type));
    if (expiryDate.empty()) {
        return SubmitResult::InvalidDate;
    }
    int permitId = nextPermitId();
    if (permitId < 1) {
        return SubmitResult::NoFreeId;
    }

    // New permits are valid in every lot (empty lotId) until reviewed.
    permits_.add(ParkingPermit(permitId, cleanPlate, applicant.getUserId(), type,
                               today, expiryDate, "", PermitStatus::PendingReview,
                               ""));
    return SubmitResult::Success;
}

std::vector<ParkingPermit> PermitController::listPending() const {
    std::vector<ParkingPermit> pending;
    for (const ParkingPermit& permit : permits_.getAll()) {
        if (permit.getStatus() == PermitStatus::PendingReview) {
            pending.push_back(permit);
        }
    }
    return pending;
}

ReviewResult PermitController::review(const User& admin, int permitId, bool approve,
                                      const std::string& rejectReason) {
    if (!admin.canReviewPermits()) {
        return ReviewResult::NotAuthorized;
    }
    if (permitId < 1) {
        return ReviewResult::UnknownPermit;
    }
    std::optional<ParkingPermit> found = permits_.findById(std::to_string(permitId));
    if (!found.has_value()) {
        return ReviewResult::UnknownPermit;
    }

    ParkingPermit permit = *found;
    if (permit.getStatus() != PermitStatus::PendingReview) {
        return ReviewResult::NotPending;
    }
    if (approve) {
        if (!permit.approve()) {
            return ReviewResult::NotPending;
        }
    } else {
        if (isBlank(rejectReason)) {
            return ReviewResult::MissingReason;
        }
        if (!permit.reject(rejectReason)) {
            return ReviewResult::NotPending;
        }
    }
    if (!permits_.update(permit)) {
        return ReviewResult::UnknownPermit;
    }
    return ReviewResult::Success;
}

std::vector<ParkingPermit> PermitController::getPermitsOf(int ownerId) const {
    std::vector<ParkingPermit> mine;
    for (const ParkingPermit& permit : permits_.getAll()) {
        if (permit.getOwnerId() == ownerId) {
            mine.push_back(permit);
        }
    }
    return mine;
}

int PermitController::nextPermitId() const {
    int highest = 0;
    for (const ParkingPermit& permit : permits_.getAll()) {
        if (permit.getPermitId() > highest) {
            highest = permit.getPermitId();
        }
    }
    if (highest == std::numeric_limits<int>::max()) {
        return 0;
    }
    return highest + 1;
}
