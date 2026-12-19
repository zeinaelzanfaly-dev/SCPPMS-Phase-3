#ifndef PENALTYTABLE_H
#define PENALTYTABLE_H

#include <map>
#include <cmath>
#include "models/Enums.h"

// PenaltyTable: stores the fine amount for each violation type (FR8).
// Only an administrator changes it, through EnforcementController.
// Header-only: the class is small, so there is no .cpp file.

class PenaltyTable {
private:
    // Fine amount for each violation type.
    std::map<ViolationType, double> amounts_;
public:
    // Largest fine amount an administrator is allowed to set.
    static constexpr double MAX_AMOUNT = 10000.0; // Maximum amount for each violation type.
    
    // Construnctor: Fills the table with a default amount for every violation type (assumed amounts, EGP),
    // so getAmount always finds a value.
PenaltyTable() {
        amounts_[ViolationType::ExpiredPermit] = 200.0;
        amounts_[ViolationType::NoPermit] = 300.0;
        amounts_[ViolationType::WrongLot] = 150.0;
        amounts_[ViolationType::Overstay] = 100.0;
    }

    // getter: Returns the fine amount for a violation type. Returns 0.0 if the type is missing
    // instead of throwing an error.
    double getAmount(ViolationType violationType) const {
        auto it = amounts_.find(violationType);
        if (it != amounts_.end()) {
            return it->second;
        }
        return 0.0; // Return 0 if the violation type is not found.
    }

    // Setter: Stores a new amount. Returns false and changes nothing if the amount is not a real number,
    // is negative, or is above MAX_AMOUNT. Returns true only when the value was stored.
    bool setAmount(ViolationType violationType, double amount) {
        if (!std::isfinite(amount) || amount < 0.0 || amount > MAX_AMOUNT) {
            return false; // Invalid amount.
        }
        amounts_[violationType] = amount;
        return true;
    }
};

#endif // PENALTYTABLE_H