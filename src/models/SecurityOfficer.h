#ifndef SECURITY_OFFICER_H
#define SECURITY_OFFICER_H

#include "models/User.h"
#include "models/Enums.h"
#include <string>
#include <vector>
#include <utility>

class SecurityOfficer : public User {
public:
    SecurityOfficer(int id, std::string name, std::string email, std::string hash, std::string badgeNumber, std::string assignedLot, int failed=0, bool locked=false)
        : User(id, std::move(name), std::move(email), std::move(hash), failed, locked)
        ,badgeNumber_(clean(badgeNumber)), assignedLot_(clean(assignedLot)) {}
    
    UserRole getRole() const override {
        return UserRole::Security;
    }

    bool canRecordViolations() const override { return true; }

    std::vector<std::string> extraFields() const override { return {badgeNumber_, assignedLot_}; }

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