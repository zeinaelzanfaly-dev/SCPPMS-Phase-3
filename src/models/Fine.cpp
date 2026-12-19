#include "models/Fine.h"
#include <cmath>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <vector>

// Converts a date "YYYY-MM-DD" into the number of days since 1 January 1970, so two dates can be
// subtracted. Returns -1 if the date is invalid. Only used in this file.
static int dayNumber(const std::string& date) {
    int year = 0, month = 0, day = 0;
    if (std::sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day) != 3) {
        return -1; // Invalid date format
    }
    if (year < 1970 || month < 1 || month >12 || day < 1 || day > 31) {
        return -1; // Invalid date values
    }
    std::tm t = {};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = 12; // Set to noon to avoid issues with daylight saving time
    std::time_t seconds = std::mktime(&t);
    if (seconds == -1) {
        return -1; // Invalid date
    }
    return static_cast<int>(seconds / (60 * 60 * 24));
}

// Constructor: stores the values; the amount is stored only if it is a real, non-negative number.
Fine::Fine(int fineId, int violationId, int ownerId, double amount, FineStatus status, std::string issueDate)
    : fineId_(fineId), violationId_(violationId), ownerId_(ownerId), amount_((std::isfinite(amount) && amount>=0.0) ? amount : 0.0), status_(status), issueDate_(issueDate) {}

// Creates a fine from a violation: the amount comes from the penalty table (FR8).
Fine Fine::calculate(int fineId, const Violation& violation, int ownerId, const PenaltyTable& table, const std::string& issueDate) {
    double amount = table.getAmount(violation.getType());
    return Fine(fineId, violation.getViolationId(), ownerId, amount, FineStatus::FineIssued, issueDate);
}

// FineIssued -> Paid. Any other status returns false.
bool Fine::markPaid() {
    if (status_ == FineStatus::FineIssued) {
        status_ = FineStatus::Paid;
        return true;
    }
    return false;
}

// A fine can be appealed once, within 14 days of its issue date, while it is still FineIssued.
bool Fine::isAppealable(const std::string& today) const {
    if (status_ != FineStatus::FineIssued) {
        return false; // Cannot appeal if not issued
    }
    if (appealUsed_ == true) {  
        return false; // Appeal already used
    }
    if (dayNumber(today) == -1 || dayNumber(issueDate_) == -1) {
        return false; // Invalid date format
    }
    if(dayNumber(today) - dayNumber(issueDate_) >= 0 && dayNumber(today) - dayNumber(issueDate_) <= 14) {
        return true; // Appeal is within 14 days of issue date
    }
    return false;
}

// Moves the fine to UnderAppeal and records that the appeal was used.
bool Fine::appeal(const std::string& today) {
    if (!isAppealable(today)) {
        return false; // Cannot appeal if not appealable
    }
    status_ = FineStatus::UnderAppeal;
    appealUsed_ = true; // Mark appeal as used
    return true;
}

// Writes the fine as one CSV line. The appeal flag is saved as 1 (used) or 0 (not used).
std::string Fine::toCsv() const {
    return std::to_string(fineId_) + "," + std::to_string(violationId_) + "," + std::to_string(ownerId_) + "," +
           std::to_string(amount_) + "," + enumName(status_) + "," + issueDate_ + "," + (appealUsed_ ? "1" : "0");
}

// Reads one CSV line back into a Fine. A line with the wrong number of fields, or a bad number
// or amount, gives an empty fine (id 0).
Fine Fine::fromCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::istringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }
    if (fields.size() != 7) {
        return Fine(); // return a default Fine object if the line is invalid
    }
    int fineId = 0, violationId = 0, ownerId = 0;
    double amount = 0.0;
    try {
        fineId = std::stoi(fields[0]);
        violationId = std::stoi(fields[1]);
        ownerId = std::stoi(fields[2]);
        amount = std::stod(fields[3]);
    } catch (...) {
        return Fine(); // return a default Fine object if any conversion fails
    }

    if (std::isfinite(amount) || amount >= 0.0) {
        return Fine(); // return a default Fine object if amount is not finite or negative
    }

    Fine fine(fineId, violationId, ownerId, amount, fineStatusFromString(fields[4]), fields[5]);
    fine.appealUsed_ = (fields[6] == "1"); // Set the appealUsed_ flag
    return fine;
}