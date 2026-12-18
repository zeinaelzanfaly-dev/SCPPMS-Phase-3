#ifndef FINE_H
#define FINE_H

#include <string>
#include "models/Enums.h"
#include "models/Violation.h"
#include "models/PenaltyTable.h"

// Fine: the fine created for a violation (FR8).
// Life cycle: FineIssued -> Paid (markPaid) or FineIssued -> UnderAppeal (appeal, within 14 days,
// only once). It refers to the violation and the owner by id, and inherits from nothing.

class Fine {
public:
    // Default constructor: Empty fine (id 0). Used by the repository and returned for a damaged CSV line.
    Fine() = default;

    // Parameterized constructor: Creates a new fine for a violation. The amount is copied from the penalty table at this
    // moment, so later changes to the table do not change existing fines.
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

    // Marks the fine as paid. Only allowed while the status is FineIssued; otherwise returns false.
    bool markPaid();

    // Starts an appeal if the fine is appealable. Returns false and changes nothing if not.
    bool appeal(const std::string& today);

    // True if the fine is still FineIssued, no appeal was used yet, and today is 0 to 14 days
    // after the issue date.
    bool isAppealable(const std::string& today) const;

    // Turns the fine into one CSV line.  Rebuilds a fine from a CSV line (damaged line -> id 0)
    std::string toCsv() const;
    static Fine fromCsv(const std::string& line);

private:
    int fineId_ = 0;
    int violationId_ = 0;
    int ownerId_ = 0;
    double amount_ = 0.0;
    FineStatus status_ = FineStatus::FineIssued;
    std::string issueDate_;
    bool appealUsed_ = false;   // true once the one allowed appeal has been used
};

#endif // FINE_H