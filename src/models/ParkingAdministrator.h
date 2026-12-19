#ifndef PARKING_ADMINISTRATOR_H
#define PARKING_ADMINISTRATOR_H

#include <string>

#include "models/Enums.h"
#include "models/User.h"

// The one role that may review permits, record violations and edit penalties.
// Header-only: it adds a public constructor and changes a few answers of User.
class ParkingAdministrator : public User {
public:
    ParkingAdministrator(int userId, const std::string& name, const std::string& email,
                         const std::string& passwordHash, int failedAttempts = 0,
                         bool isLocked = false, const std::string& lockedUntil = "")
        : User(userId, name, email, passwordHash, failedAttempts, isLocked, lockedUntil) {}

    UserRole getRole() const override { return UserRole::Administrator; }
    bool canReviewPermits() const override { return true; }
    bool canRecordViolations() const override { return true; }

    // An administrator has no role-specific columns in the CSV line.
    std::string extraFields() const override { return ""; }
};

#endif
