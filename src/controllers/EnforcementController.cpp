#include "controllers/EnforcementController.h"
#include <cctype>
#include <string>


static bool matchesShape(const std::string& text, const std::string& shape) {
    if (text.size() != shape.size()) {
        return false;
    }
    for (std::size_t i=0; i<shape.size(); ++i) {
        if (shape[i] == 'd') {
            if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
                return false;
            }
        } else if (text[i] != shape[i]) {
            return false;
        }
    }
    return true;
}

bool EnforcementController::isValidDate(const std::string& date) {
    if (!matchesShape(date, "dddd-dd-dd")) {
        return false;
    }
    
    int year = 0 , month = 0, day = 0;
    try {
    year = std::stoi(date.substr(0, 4));
    month = std::stoi(date.substr(5,2));
    day = std::stoi(date.substr(8,2));
    } catch (...) {
        return false;
    }
    
    if (!(year>=2000 && year<=2100 && month>=1 && month<=12 && day>=1 && day<=31)) {
        return false;
    }
    return true;
}

bool EnforcementController::isValidDateTime(const std::string& dateTime) {
    if(!matchesShape(dateTime, "dddd-dd-dd dd:dd")) {
        return false;
    }
    if (!isValidDate(dateTime.substr(0, 10))) {
        return false;
    }

    int hour = 0, minute = 0;
    try{
    hour = std::stoi(dateTime.substr(11, 2));
    minute = std::stoi(dateTime.substr(14, 2));
    } catch (...) {
        return false;
    }

    if (!(hour>=0 && hour<=23 && minute>=0 && minute<=59)) {
        return false;
    }
    return true;
}

int EnforcementController::nextViolationId() const {
    int maxId = 0;
    for (const auto& violation:violations_.getAll()) {
        if (violation.getViolationId() > maxId) {
            maxId = violation.getViolationId();
        }
    }
    return maxId +1;
}

int EnforcementController::nextFineId() const {
    int maxId = 0;
    for (const auto& fine:fines_.getAll()) {
        if (fine.getFineId() > maxId) {
            maxId = fine.getFineId();
        }
    }
    return maxId + 1;
}
