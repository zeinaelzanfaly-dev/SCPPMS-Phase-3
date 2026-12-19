#ifndef PARKING_LOT_H
#define PARKING_LOT_H

#include <string>
#include "models/Enums.h"

class ParkingLot {
public:
    ParkingLot(std::string lotId,
               std::string name,
               int capacity,
               int availableSpaces,
               std::string zoneType,
               LotStatus status = LotStatus::Available);

    const std::string& getLotId() const;
    const std::string& getName() const;
    int getCapacity() const;
    int getAvailableSpaces() const;
    const std::string& getZoneType() const;
    LotStatus getStatus() const;
    std::string getId() const;

    bool updateAvailability(int delta);
    bool correctLotCount(int count);

    bool isFull() const;
    bool isClosed() const;
    bool close();
    bool reopen();

    std::string toCsv() const;
    static ParkingLot fromCsv(const std::string& line);

private:
    std::string lotId_;
    std::string name_;
    int capacity_;
    int availableSpaces_;
    std::string zoneType_;
    LotStatus status_;
};

#endif
