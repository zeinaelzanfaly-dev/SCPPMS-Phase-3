#ifndef FINE_H
#define FINE_H

#include <string>
#include "models/Enums.h"
#include "models/Violation.h"
#include "models/PenaltyTable.h"

class Fine {
public:
    // Default constructor
    Fine() = default;
    // Parameterized constructor
    Fine(int fineId, int violationId, int ownerId, double amount, FineStatus status, std::string issueDate);

    static Fine calculate(int fineId, const Violation& violation, int ownerId, const PenaltyTable& table, const std::string& issueDate);

    // inline getters
    int getFineId() const { return fineId_; }
    int getViolationId() const { return violationId_;}
    int getOwnerId() const { return ownerId_; }
    double getAmount() const { return amount_; }
    FineStatus getStatus() const { return status_; }
    const std::string& getIssueDate() const { return issueDate_; }

    // getId() returns std::to_string(fineId)
    std::string getId() const { return std::to_string(fineId_); }

    // Methods
    bool markPaid();
    bool appeal(const std::string& today);
    bool isAppealable(const std::string& today) const;

    // Convert Fine object to and from CSV format
    std::string toCsv() const;
    static Fine fromCsv(const std::string& line);

private:
    int fineId_ = 0;
    int violationId_ = 0;
    int ownerId_ = 0;
    double amount_ = 0.0;
    FineStatus status_ = FineStatus::FineIssued;
    std::string issueDate_;
    bool appealUsed_ = false; // Indicates whether the appeal has been used or not.
};

#endif // FINE_H