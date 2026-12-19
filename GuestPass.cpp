#include "models/GuestPass.h"

#include <vector>

#include "util/Csv.h"
#include "util/Text.h"

GuestPass::GuestPass(int permitId, const std::string& plateNumber, int ownerId,
                     const std::string& permitType, const std::string& issueDate,
                     const std::string& expiryDate, const std::string& lotId,
                     PermitStatus status, const std::string& rejectReason,
                     const std::string& visitorName, int hostId)
    : ParkingPermit(permitId, plateNumber, ownerId, permitType, issueDate,
                    expiryDate, lotId, status, rejectReason),
      visitorName_(cleanText(visitorName)),
      hostId_(hostId) {}

std::string GuestPass::getVisitorName() const { return visitorName_; }
int GuestPass::getHostId() const { return hostId_; }

bool GuestPass::issue(int hostId) {
    if (hostId < 1 || isBlank(visitorName_)) {
        return false;
    }
    if (!approve()) {
        return false;  // not pending, so nothing changes
    }
    hostId_ = hostId;
    return true;
}

bool GuestPass::renew(const std::string&, const std::string&) {
    return false;
}

std::string GuestPass::toCsv() const {
    return ParkingPermit::toCsv() + "," + visitorName_ + "," +
           std::to_string(hostId_);
}

GuestPass GuestPass::fromCsv(const std::string& line) {
    const GuestPass damaged(0, "", 0, "", "", "", "",
                            PermitStatus::PendingReview, "", "", 0);

    std::vector<std::string> f = splitCsvLine(line);
    if (f.size() != FIELD_COUNT) {
        return damaged;
    }
    std::vector<std::string> baseFields(
        f.begin(), f.begin() + static_cast<std::ptrdiff_t>(ParkingPermit::FIELD_COUNT));
    ParkingPermit base = ParkingPermit::fromCsv(joinCsvFields(baseFields));
    if (base.getId().empty()) {
        return damaged;
    }
    int hostId = 0;
    if (isBlank(f[9]) || !tryParseInt(f[10], hostId) || hostId < 0) {
        return damaged;
    }
    return GuestPass(base.getPermitId(), base.getPlateNumber(), base.getOwnerId(),
                     base.getPermitType(), base.getIssueDate(),
                     base.getExpiryDate(), base.getLotId(), base.getStatus(),
                     base.getRejectReason(), f[9], hostId);
}
