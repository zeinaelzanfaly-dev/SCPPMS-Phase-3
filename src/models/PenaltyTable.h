#ifndef PENALTYTABLE_H
#define PENALTYTABLE_H

#include <map>
#include <cmath>
#include "models/Enums.h"

class PenaltyTable {
private:
    // A std::map from ViolationType to amount of fine(double).
    std::map<ViolationType, double> amounts_;
public:
    static constexpr double MAX_AMOUNT = 10000.0; // Maximum amount for each violation type.
    // constructor. It fills the map with a default amount for each of the four types. Default amounts (assumed, in EGP):
PenaltyTable() {
        amounts_[ViolationType::ExpiredPermit] = 200.0;
        amounts_[ViolationType::NoPermit] = 300.0;
        amounts_[ViolationType::WrongLot] = 150.0;
        amounts_[ViolationType::Overstay] = 100.0;
    }
    // getter and setter for the amount of fine for a given violation type.
    double getAmount(ViolationType violationType) const {
        auto it = amounts_.find(violationType);
        if (it != amounts_.end()) {
            return it->second;
        }
        return 0.0; // Return 0 if the violation type is not found.
    }
    bool setAmount(ViolationType violationType, double amount) {
        if (!std::isfinite(amount) || amount < 0.0 || amount > MAX_AMOUNT) {
            return false; // Invalid amount.
        }
        amounts_[violationType] = amount;
        return true;
    }
};

#endif // PENALTYTABLE_H