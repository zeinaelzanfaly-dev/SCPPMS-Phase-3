#include "models/Violation.h"
#include <sstream>
#include <vector>

// helper function to clean the fields of the CSV line
static std::string cleanField(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (c == ',' || c == '\n'|| c=='\r') {
            c = ' ';
        }
    }
    return result;
}

// Constructor: stores the values. Plate and location are cleaned first.
Violation::Violation(int violationId, std::string plateNumber, std::string dateTime, std::string location, ViolationType type) : violationId_(violationId), plateNumber_(cleanField(plateNumber)), dateTime_(dateTime), location_(cleanField(location)), type_(type) {}

// getters
int Violation::getViolationId() const {
    return violationId_;
}
std::string Violation::getPlateNumber() const {
    return plateNumber_;
}
std::string Violation::getDateTime() const {
    return dateTime_;
}
std::string Violation::getLocation() const {
    return location_;
}
ViolationType Violation::getType() const {
    return type_;
}

// getId() returns std::to_string(violationId)
std::string Violation::getId() const {
    return std::to_string(violationId_);
}

// Writes the violation as one CSV line, in the same order the constructor takes the values.
std::string Violation::toCsv() const {
    return std::to_string(violationId_) + "," + plateNumber_ + "," + dateTime_ + "," + location_ + "," + enumName(type_);
}

// Reads one CSV line back into a Violation. It never crashes: a line with the wrong number of
// fields, or an id that is not a number, gives an empty violation (id 0).
Violation Violation::fromCsv(const std::string& line) {
    
    // 1. Split the line at commas
    std::vector<std::string> fields;
    std::istringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }
    // 2. A valid line has exactly 5 fields
    if (fields.size() != 5) {
        return Violation(); // return a default Violation object if the line is invalid
    }
    // 3. Convert the id safely
    int id = 0;
    try {
        id = std::stoi(fields[0]);
    } catch (...) {
        return Violation();  // return a default Violation object if the id is invalid  
    }
    // 4. Rebuild the type, then the object
    ViolationType type = violationTypeFromString(fields[4]);
    return Violation(id, fields[1], fields[2], fields[3], type);
}