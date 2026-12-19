#ifndef PERMIT_CONTROLLER_H
#define PERMIT_CONTROLLER_H

#include <string>
#include <vector>

#include "models/ParkingPermit.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "repositories/IRepository.h"

// Possible outcomes of applying for a permit. The controller never prints:
// the view turns these into messages.
enum class SubmitResult {
    Success,
    MissingFields,    // plate or permit type empty
    InvalidType,      // not "Semester" or "AcademicYear"
    UnknownVehicle,   // no registered vehicle has this plate
    NotOwner,         // the vehicle belongs to someone else
    DuplicatePermit,  // this plate already has a pending/active/suspended permit
    InvalidDate,      // permit dates could not be worked out
    NoFreeId          // permit numbers ran out (damaged data)
};

// Possible outcomes of an administrator's review.
enum class ReviewResult {
    Success,
    NotAuthorized,  // the user may not review permits
    UnknownPermit,  // no permit has this number
    NotPending,     // already approved, rejected, ...
    MissingReason   // rejecting needs a reason
};

// Use cases for permits. Never prints, never reads input, never throws for
// user mistakes: wrong input comes back as a result value.
class PermitController {
public:
    PermitController(IRepository<ParkingPermit>& permits,
                     IRepository<Vehicle>& vehicles);

    // A user applies for a permit for one of their own registered vehicles.
    SubmitResult submitApplication(const User& applicant, const std::string& plate,
                                   const std::string& permitType);

    // Permits waiting for review (empty list if none).
    std::vector<ParkingPermit> listPending() const;

    // An administrator approves (approve = true) or rejects a permit.
    // rejectReason is only used when rejecting.
    ReviewResult review(const User& admin, int permitId, bool approve,
                        const std::string& rejectReason);

    // All permits of one owner (empty list if none).
    std::vector<ParkingPermit> getPermitsOf(int ownerId) const;

private:
    int nextPermitId() const;  // 0 if no id is left

    IRepository<ParkingPermit>& permits_;
    IRepository<Vehicle>& vehicles_;
};

#endif