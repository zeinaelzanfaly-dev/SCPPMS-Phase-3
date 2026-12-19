#ifndef LOT_CONTROLLER_H
#define LOT_CONTROLLER_H

#include <string>
#include <vector>

#include "models/ParkingLot.h"
#include "repositories/IRepository.h"

class LotController {
public:
    explicit LotController(IRepository<ParkingLot>& lots);

    std::vector<ParkingLot> getAllLots() const;
    bool applyEvent(const std::string& lotId, int delta);
    bool correctCount(const std::string& lotId, int count);
    std::string availabilityText(const ParkingLot& lot) const;
    bool closeLot(const std::string& lotId);
    bool reopenLot(const std::string& lotId);

private:
    IRepository<ParkingLot>& lots_;
};

#endif
