#ifndef SEED_DATA_H
#define SEED_DATA_H

#include "models/ParkingLot.h"
#include "repositories/IRepository.h"

namespace seed_data {

// Seeds default campus lots (matching AT-05 and AT-06 preconditions)
// only if the repository is currently empty.
void seedLots(IRepository<ParkingLot>& lots);

}  // namespace seed_data

#endif