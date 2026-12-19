#ifndef SECURITY_OFFICER_H
#define SECURITY_OFFICER_H

#include "models/User.h"
#include "models/Enums.h"
#include <string>

// SecurityOfficer: a kind of User who is allowed to record violations (FR7).
// It adds a badge number and an assigned lot. Header-only.

class SecurityOfficer : public User {
public:

    // Passes the common user data up to User, then stores the officer's own values.
    // Commas and line breaks are removed from them, because they are saved in the CSV file.
    SecurityOfficer(int id, const std::string& name, const std::string& email,
                    const std::string& hash, const std::string& badgeNumber,
                    const std::string& assignedLot, int failed = 0, bool locked = false,
                    const std::string& lockedUntil = "")
        : User(id, name, email, hash, failed, locked, lockedUntil),
          badgeNumber_(clean(badgeNumber)),
          assignedLot_(clean(assignedLot)) {}
    
    UserRole getRole() const override {
        return UserRole::Security;
    }

    // This user's role is Security.
    bool canRecordViolations() const override { return true; }

    // The officer's own values, added at the end of the user's CSV line.
    std::string extraFields() const override { return badgeNumber_ + "," + assignedLot_; }

    // Getters
    const std::string& getBadgeNumber() const { return badgeNumber_; }
    const std::string& getAssignedLot() const { return assignedLot_; }

private:
    std::string badgeNumber_;
    std::string assignedLot_;

    // Helper function to clean the fields of the CSV line
    static std::string clean(const std::string& text) {
        std::string result = text;
        for (char& c : result) {
            if (c == ',' || c == '\n' || c == '\r') {
                c = ' ';
            }
        }
        return result;
    }

};

#endif // SECURITY_OFFICER_H