#ifndef GUEST_PASS_H
#define GUEST_PASS_H

#include <cstddef>
#include <string>

#include "models/Enums.h"
#include "models/ParkingPermit.h"

// A short pass for a visitor, vouched for by a host. It is a ParkingPermit
// (so the gate can check it like any other permit) plus the visitor's name
// and the host's user id. hostId_ 0 means "no host yet".
class GuestPass : public ParkingPermit {
public:
    static constexpr const char* PERMIT_TYPE = "Guest";
    static constexpr std::size_t FIELD_COUNT = ParkingPermit::FIELD_COUNT + 2;

    GuestPass(int permitId, const std::string& plateNumber, int ownerId,
              const std::string& permitType, const std::string& issueDate,
              const std::string& expiryDate, const std::string& lotId,
              PermitStatus status, const std::string& rejectReason,
              const std::string& visitorName, int hostId);

    std::string getVisitorName() const;
    int getHostId() const;

    // The host vouches for the visitor: PendingReview -> Active and the host
    // is recorded. false if hostId < 1 or the pass is not pending.
    bool issue(int hostId);

    // Guest passes are never renewed, a new one is issued instead.
    bool renew(const std::string& newType, const std::string& today) override;

    std::string toCsv() const override;
    static GuestPass fromCsv(const std::string& line);

private:
    std::string visitorName_;
    int hostId_;
};

#endif
