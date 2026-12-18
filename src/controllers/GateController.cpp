#include "controllers/GateController.h"

#include <cctype>
#include <optional>
#include <vector>

namespace {

bool isSafeText(const std::string& text) {
    return !text.empty() &&
           text.find(',') == std::string::npos &&
           text.find('\n') == std::string::npos &&
           text.find('\r') == std::string::npos;
}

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

GateController::GateController(IRepository<ParkingPermit>& permits,
                               IRepository<ParkingLot>& lots)
    : permits_(permits), lots_(lots), gate_(1, "ANPR") {}

AccessDecision GateController::requestEntry(const std::string& plate,
                                            const std::string& lotId,
                                            const std::string& today) {
    if (!isSafeText(plate) || !isSafeText(lotId)) {
        return {false, "no valid permit or guest pass"};
    }
    if (!isValidDateFormat(today)) {
        return {false, "invalid date format"};
    }

    std::optional<ParkingLot> foundLot = lots_.findById(lotId);
    if (!foundLot.has_value()) {
        return {false, "permit not valid for this lot"};
    }

    ParkingLot lot = foundLot.value();
    if (lot.isClosed()) {
        return {false, "lot closed"};
    }

    const std::vector<ParkingPermit> permits = permits_.getAll();
    const AccessDecision decision = gate_.verifyAccess(plate, lotId, today, permits);
    if (!decision.approved) {
        return decision;
    }

    if (lot.isFull()) {
        return {false, "Full"};
    }

    if (lot.updateAvailability(-1)) {
        lots_.update(lot);
    }

    return decision;
}