#ifndef PARKING_SPACE_H
#define PARKING_SPACE_H

#include <string>
#include <utility>

class ParkingSpace {
public:
    ParkingSpace(int spaceId,
                 std::string lotId,
                 std::string zoneType,
                 bool isReserved = false,
                 bool isOccupied = false)
        : spaceId_(spaceId),
          lotId_(std::move(lotId)),
          zoneType_(std::move(zoneType)),
          isReserved_(isReserved),
          isOccupied_(isOccupied) {}

    int getSpaceId() const { return spaceId_; }
    const std::string& getLotId() const { return lotId_; }
    const std::string& getZoneType() const { return zoneType_; }
    bool isReserved() const { return isReserved_; }
    bool isOccupied() const { return isOccupied_; }
    bool isFree() const { return !isOccupied_; }

    bool setOccupied(bool state) {
        if (isOccupied_ == state) {
            return false;
        }
        isOccupied_ = state;
        return true;
    }

private:
    int spaceId_;
    std::string lotId_;
    std::string zoneType_;
    bool isReserved_;
    bool isOccupied_;
};

#endif