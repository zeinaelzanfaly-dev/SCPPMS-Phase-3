#include "models/Gate.h"

#include <cctype>

#include "models/Enums.h"
#include "util/Text.h"

namespace {

bool isValidDateFormat(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) {
            return false;
        }
    }
    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1900 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    const bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = 31;
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        maxDay = 30;
    } else if (month == 2) {
        maxDay = isLeap ? 29 : 28;
    }
    return day <= maxDay;
}

}  // namespace

Gate::Gate(int gateId, std::string readerType)
    : gateId_(gateId), readerType_(std::move(readerType)) {}

int Gate::getGateId() const {
    return gateId_;
}

const std::string& Gate::getReaderType() const {
    return readerType_;
}

AccessDecision Gate::verifyAccess(const std::string& plate,
                                  const std::string& lotId,
                                  const std::string& today,
                                  const std::vector<ParkingPermit>& permits) const {
    if (plate.empty() || lotId.empty()) {
        return {false, "no valid permit or guest pass"};
    }
    if (!isValidDateFormat(today)) {
        return {false, "invalid date format"};
    }

    bool sawExpired = false;
    bool sawWrongLot = false;

    for (const auto& permit : permits) {
        if (!samePlate(permit.getPlateNumber(), plate)) {
            continue;
        }

        if (permit.isValid(lotId, today)) {
            return {true, ""};
        }

        const PermitStatus status = permit.getStatus();
        if (status == PermitStatus::Expired ||
            (status == PermitStatus::Active && permit.isExpired(today))) {
            sawExpired = true;
        } else if (status == PermitStatus::Active &&
                   permit.getLotId() != lotId) {
            sawWrongLot = true;
        }
    }

    if (sawWrongLot) {
        return {false, "permit not valid for this lot"};
    }
    if (sawExpired) {
        return {false, "permit expired"};
    }
    return {false, "no valid permit or guest pass"};
}