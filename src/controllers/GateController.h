#ifndef GATE_CONTROLLER_H
#define GATE_CONTROLLER_H

#include <string>

#include "models/Gate.h"
#include "models/ParkingLot.h"
#include "models/ParkingPermit.h"
#include "repositories/IRepository.h"

class GateController {
public:
    GateController(IRepository<ParkingPermit>& permits,
                   IRepository<ParkingLot>& lots);

    AccessDecision requestEntry(const std::string& plate,
                                const std::string& lotId,
                                const std::string& today);

private:
    IRepository<ParkingPermit>& permits_;
    IRepository<ParkingLot>& lots_;
    Gate gate_;
};

#endif