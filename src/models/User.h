// models/User.h (Member A, FR1 / NFR3 / NFR5): abstract base of every account. Holds the
// credentials, the 3-strike lock and the session flag. Subclassed by Student, FacultyMember,
// SecurityOfficer and ParkingAdministrator; stored by UserRepository, driven by AuthController.
#pragma once

#include <string>
#include "models/Enums.h"

class User {
private:
    static std::string addMinutes(const std::string& dateTime, int minutes);

    int userId_;
    std::string name_;
    std::string email_;
    std::string passwordHash_;
    int failedAttempts_;
    bool isLocked_;
    std::string lockedUntil_;
    bool isLoggedIn_; // session only, never written to CSV

protected:
    User(int userId, const std::string& name, const std::string& email,
         const std::string& passwordHash, int failedAttempts = 0,
         bool isLocked = false, const std::string& lockedUntil = "");

public:
    static constexpr int MAX_FAILED_ATTEMPTS = 3;
    static constexpr int LOCK_MINUTES = 15;

    virtual ~User() = default;
    virtual UserRole getRole() const = 0;
    virtual bool canReviewPermits() const;      // false by default
    virtual bool canRecordViolations() const;   // false by default
    virtual std::string extraFields() const = 0; // CSV tail (subclass fields)

    // dateTime is "YYYY-MM-DD HH:MM". Returns true only on a successful login.
    bool login(const std::string& password, const std::string& dateTime);
    bool logout();                              // false if not logged in
    bool lockAccount(const std::string& until); // false if until is empty
    bool unlockAccount();                       // false if nothing to clear

    bool isLoggedIn() const;
    bool isLocked() const;
    int getUserId() const;
    int getFailedAttempts() const;
    std::string getName() const;
    std::string getEmail() const;
    std::string getPasswordHash() const;
    std::string getId() const;  // std::to_string(userId_)
    std::string toCsv() const;  // id,role,name,email,hash,failed,locked,lockedUntil,<extraFields>
};
