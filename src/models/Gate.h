#ifndef GATE_H
#define GATE_H

#include <string>
#include <vector>

#include "models/ParkingPermit.h"

struct AccessDecision {
    bool approved;
    std::string reason;
};

class Gate {
public:
    Gate(int gateId, std::string readerType);

    int getGateId() const;
    const std::string& getReaderType() const;

    AccessDecision verifyAccess(const std::string& plate,
                                const std::string& lotId,
                                const std::string& today,
                                const std::vector<ParkingPermit>& permits) const;

private:
    int gateId_;
    std::string readerType_;
};

#endif