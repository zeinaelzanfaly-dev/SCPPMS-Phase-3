#ifndef FACULTY_MEMBER_H
#define FACULTY_MEMBER_H

#include <string>
#include "models/User.h"
#include "Enums.h"

class FacultyMember:public User
{
private:
    std::string employeeId_;
    std::string department_;
public:
    FacultyMember(int userId,
            const std::string& name,
            const std::string& email,
            const std::string& passwordHash,
            int failedAttempts,
            bool isLocked,
            const std::string& lockedUntil,
            const std::string& employeeId,
            const std::string& department)
        : User(userId, name, email, passwordHash,
        failedAttempts, isLocked, lockedUntil),
        employeeId_(employeeId),department_(department){}

        UserRole getRole() const override { return UserRole::FacultyMember; }

        std::string extraFields() const override {
        return employeeId_ + "," + department_; }

        std::string getEmployeeId() const { return employeeId_; }
        std::string getDepartment()const {return department_; }

};

#endif //FACULTYMEMBER_h
