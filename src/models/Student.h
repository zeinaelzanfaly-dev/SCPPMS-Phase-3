#ifndef STUDENT_H
#define STUDENT_H

#include <string>
#include "models/User.h"
#include "Enums.h"

class Student : public User {
private:
    std::string studentId_;
    bool hasDisabilityEntitlement_;

public:
//constructor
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

    UserRole getRole() const override { return UserRole::Student; } //implements the pure virtual getRole() const=0 to initiate Student

    std::string extraFields() const override {
        return studentId_ + "," + (hasDisabilityEntitlement_ ? "1" : "0");
    }

    std::string getStudentId() const { return studentId_; }
    bool hasDisabilityEntitlement() const { return hasDisabilityEntitlement_; }

};

#endif // STUDENT_H
