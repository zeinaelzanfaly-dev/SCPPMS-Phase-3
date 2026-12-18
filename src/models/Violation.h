#ifndef VIOLATION_H
#define VIOLATION_H

#include <string>
#include "models/Enums.h"

// Violation: one recorded parking violation (FR7).
// It is linked to a vehicle by its plate number, and so to the vehicle's owner.
// It only holds data; EnforcementController does the checking.

class Violation {
public:
    // Constructors
    // Default constructor: Empty violation (id 0). Used by the repository and returned for a damaged CSV line.
    Violation() = default;

    // Parameterized constructor: Creates a violation with all its values. Commas and line breaks are removed from the
    // plate and location so the CSV file stays valid.
    Violation(int violationId, std::string plateNumber, std::string dateTime, std::string location, ViolationType type);

 // Getters: they only read the object and never change it.
    int getViolationId() const;
    std::string getViolationType() const;
    std::string getPlateNumber() const;
    std::string getDateTime() const;
    std::string getLocation() const;
    ViolationType getType() const;

    // The id as text. The repository uses it to find the violation.
    std::string getId() const;
    
    // Turns the violation into one CSV line: id,plate,dateTime,location,type.
    std::string toCsv() const;

    // Rebuilds a violation from a CSV line. A damaged line returns an empty violation (id 0).
    static Violation fromCsv(const std::string& line);
private:
    int violationId_ = 0;       //unique number
    std::string plateNumber_;   //links the violation to a vehicle
    std::string dateTime_;      //"YYY-MM-DD HH:MM"
    std::string location_;      //where it happened
    ViolationType type_ = ViolationType::ExpiredPermit;     //kind of violation
};

#endif // VIOLATION_H