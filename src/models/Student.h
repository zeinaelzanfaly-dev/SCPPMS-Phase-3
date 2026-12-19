// models/Student.h (Member A, FR1): student account. Adds studentId and the disability
// entitlement flag (used by permit rules) to User; saved to CSV by UserRepository.
#pragma once

#include <string>
#include "models/User.h"
#include "models/Enums.h"

class Student : public User {
private:
    std::string studentId_;
    bool hasDisabilityEntitlement_;

public:
    Student(int userId,
            const std::string& name,
            const std::string& email,
            const std::string& passwordHash,
            int failedAttempts,
            bool isLocked,
            const std::string& lockedUntil,
            const std::string& studentId,
            bool hasDisabilityEntitlement)
        : User(userId, name, email, passwordHash,
               failedAttempts, isLocked, lockedUntil),
          studentId_(studentId),
          hasDisabilityEntitlement_(hasDisabilityEntitlement) {}

    UserRole getRole() const override { return UserRole::Student; }

    std::string extraFields() const override {
        return studentId_ + "," + (hasDisabilityEntitlement_ ? "1" : "0");
    }

    std::string getStudentId() const { return studentId_; }
    bool hasDisabilityEntitlement() const { return hasDisabilityEntitlement_; }
};
