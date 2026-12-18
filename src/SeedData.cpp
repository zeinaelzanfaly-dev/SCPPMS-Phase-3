#include "SeedData.h"

#include "models/Enums.h"

namespace seed_data {

void seedLots(IRepository<ParkingLot>& lots) {
    if (!lots.getAll().empty()) {
        return;
    }

    // Matches AT-05 preconditions: LotA starts 10/50, LotB starts 1/30.
    // LotC provides a dedicated visitor lot.
    lots.add(ParkingLot("LotA", "Main Student Lot", 50, 10, "Student", LotStatus::Available));
    lots.add(ParkingLot("LotB", "Faculty Lot", 30, 1, "Faculty", LotStatus::Available));
    lots.add(ParkingLot("LotC", "Visitor Lot", 20, 20, "Visitor", LotStatus::Available));
}

}  // namespace seed_data