#include "controllers/LotController.h"

#include <optional>

namespace {

bool isSafeId(const std::string& id) {
    return !id.empty() &&
           id.find(',') == std::string::npos &&
           id.find('\n') == std::string::npos &&
           id.find('\r') == std::string::npos;
}

}  // namespace

LotController::LotController(IRepository<ParkingLot>& lots) : lots_(lots) {}

std::vector<ParkingLot> LotController::getAllLots() const {
    return lots_.getAll();
}

bool LotController::applyEvent(const std::string& lotId, int delta) {
    if (!isSafeId(lotId) || delta == 0) {
        return false;
    }
    std::optional<ParkingLot> found = lots_.findById(lotId);
    if (!found.has_value()) {
        return false;
    }
    ParkingLot lot = found.value();
    if (!lot.updateAvailability(delta)) {
        return false;
    }
    return lots_.update(lot);
}

bool LotController::correctCount(const std::string& lotId, int count) {
    if (!isSafeId(lotId) || count < 0) {
        return false;
    }
    std::optional<ParkingLot> found = lots_.findById(lotId);
    if (!found.has_value()) {
        return false;
    }
    ParkingLot lot = found.value();
    if (!lot.correctLotCount(count)) {
        return false;
    }
    return lots_.update(lot);
}

std::string LotController::availabilityText(const ParkingLot& lot) const {
    if (lot.isClosed()) {
        return "Closed";
    }
    if (lot.isFull()) {
        return "Full";
    }
    return std::to_string(lot.getAvailableSpaces());
}

bool LotController::closeLot(const std::string& lotId) {
    if (!isSafeId(lotId)) {
        return false;
    }
    std::optional<ParkingLot> found = lots_.findById(lotId);
    if (!found.has_value()) {
        return false;
    }
    ParkingLot lot = found.value();
    if (!lot.close()) {
        return false;
    }
    return lots_.update(lot);
}

bool LotController::reopenLot(const std::string& lotId) {
    if (!isSafeId(lotId)) {
        return false;
    }
    std::optional<ParkingLot> found = lots_.findById(lotId);
    if (!found.has_value()) {
        return false;
    }
    ParkingLot lot = found.value();
    if (!lot.reopen()) {
        return false;
    }
    return lots_.update(lot);
}
