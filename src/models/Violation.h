#ifndef VIOLATION_H
#define VIOLATION_H

#include <string>
#include "models/Enums.h"

class Violation {
public:
    // Constructors
    // Default constructor
    Violation() = default;
    // Parameterized constructor
    Violation(int violationId, std::string plateNumber, std::string dateTime, std::string location, ViolationType type);
    // Getters
    int getViolationId() const;
    std::string getViolationType() const;
    std::string getPlateNumber() const;
    std::string getDateTime() const;
    std::string getLocation() const;
    ViolationType getType() const;
    // getId() returns std::to_string(violationId)
    std::string getId() const;
    
    std::string toCsv() const;
    static Violation fromCsv(const std::string& line);
private:
    int violationId_ = 0;
    std::string plateNumber_;
    std::string dateTime_;
    std::string location_;
    ViolationType type_ = ViolationType::ExpiredPermit;
};

#endif // VIOLATION_H