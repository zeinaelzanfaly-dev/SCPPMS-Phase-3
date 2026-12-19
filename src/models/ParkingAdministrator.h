#ifndef PARKING_ADMINISTRATOR_H
#define PARKING_ADMINISTRATOR_H

#include "models/Enums.h"
#include "models/User.h"

// The one role that may review permits and record violations.
// Header-only: it only changes three answers of User.
class ParkingAdministrator : public User {
public:
    using User::User;  // same constructors as User (written by Member A)

    UserRole getRole() const override { return UserRole::Administrator; }
    bool canReviewPermits() const override { return true; }
    bool canRecordViolations() const override { return true; }
};

#endif
