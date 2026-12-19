#include "models/ParkingPermit.h"

#include <vector>

#include "util/Csv.h"
#include "util/Date.h"
#include "util/Text.h"

ParkingPermit::ParkingPermit(int permitId, const std::string& plateNumber,
                             int ownerId, const std::string& permitType,
                             const std::string& issueDate,
                             const std::string& expiryDate,
                             const std::string& lotId, PermitStatus status,
                             const std::string& rejectReason)
    : permitId_(permitId),
      plateNumber_(cleanText(plateNumber)),
      ownerId_(ownerId),
      permitType_(cleanText(permitType)),
      issueDate_(cleanText(issueDate)),
      expiryDate_(cleanText(expiryDate)),
      lotId_(cleanText(lotId)),
      status_(status),
      rejectReason_(cleanText(rejectReason)) {}

int ParkingPermit::getPermitId() const { return permitId_; }
std::string ParkingPermit::getPlateNumber() const { return plateNumber_; }
int ParkingPermit::getOwnerId() const { return ownerId_; }
std::string ParkingPermit::getPermitType() const { return permitType_; }
std::string ParkingPermit::getIssueDate() const { return issueDate_; }
std::string ParkingPermit::getExpiryDate() const { return expiryDate_; }
std::string ParkingPermit::getLotId() const { return lotId_; }
PermitStatus ParkingPermit::getStatus() const { return status_; }
std::string ParkingPermit::getRejectReason() const { return rejectReason_; }

std::string ParkingPermit::getId() const {
    if (permitId_ < 1) {
        return "";  // not a real permit (e.g. a damaged CSV line)
    }
    return std::to_string(permitId_);
}

bool ParkingPermit::approve() {
    if (status_ != PermitStatus::PendingReview) {
        return false;
    }
    status_ = PermitStatus::Active;
    return true;
}

bool ParkingPermit::reject(const std::string& reason) {
    std::string cleaned = cleanText(reason);
    if (status_ != PermitStatus::PendingReview || cleaned.empty()) {
        return false;
    }
    status_ = PermitStatus::Rejected;
    rejectReason_ = cleaned;
    return true;
}

bool ParkingPermit::suspend() {
    if (status_ != PermitStatus::Active) {
        return false;
    }
    status_ = PermitStatus::Suspended;
    return true;
}

bool ParkingPermit::reinstate() {
    if (status_ != PermitStatus::Suspended) {
        return false;
    }
    status_ = PermitStatus::Active;
    return true;
}

bool ParkingPermit::markExpired() {
    if (status_ != PermitStatus::Active && status_ != PermitStatus::Suspended) {
        return false;
    }
    status_ = PermitStatus::Expired;
    return true;
}

bool ParkingPermit::renew(const std::string& newType, const std::string& today) {
    if (!isValidPermitType(newType) || !isValidDate(today)) {
        return false;
    }
    if (status_ != PermitStatus::Active && status_ != PermitStatus::Expired) {
        return false;
    }
    if (!isExpired(today)) {
        return false;  // still running, nothing to renew yet
    }
    std::string newExpiry = addMonths(today, monthsForType(newType));
    if (newExpiry.empty()) {
        return false;
    }
    permitType_ = newType;
    issueDate_ = today;
    expiryDate_ = newExpiry;
    status_ = PermitStatus::PendingReview;
    rejectReason_.clear();
    return true;
}

bool ParkingPermit::isExpired(const std::string& today) const {
    if (status_ == PermitStatus::Expired) {
        return true;
    }
    if (!isValidDate(today) || !isValidDate(expiryDate_)) {
        return true;  // cannot prove it is still valid, so be safe
    }
    return compareDates(expiryDate_, today) < 0;
}

bool ParkingPermit::isValid(const std::string& lotId, const std::string& today) const {
    if (status_ != PermitStatus::Active || isExpired(today)) {
        return false;
    }
    return lotId_.empty() || lotId_ == lotId;
}

std::string ParkingPermit::toCsv() const {
    std::vector<std::string> fields = {
        std::to_string(permitId_), plateNumber_,      std::to_string(ownerId_),
        permitType_,               issueDate_,        expiryDate_,
        lotId_,                    enumName(status_), rejectReason_};
    return joinCsvFields(fields);
}

ParkingPermit ParkingPermit::fromCsv(const std::string& line) {
    const ParkingPermit damaged(0, "", 0, "", "", "", "",
                                PermitStatus::PendingReview, "");

    std::vector<std::string> f = splitCsvLine(line);
    if (f.size() != FIELD_COUNT) {
        return damaged;
    }
    int permitId = 0;
    int ownerId = 0;
    if (!tryParseInt(f[0], permitId) || permitId < 1) return damaged;
    if (!tryParseInt(f[2], ownerId) || ownerId < 1) return damaged;
    if (isBlank(f[1]) || isBlank(f[3])) return damaged;
    if (!isValidDate(f[4]) || !isValidDate(f[5])) return damaged;
    if (compareDates(f[4], f[5]) > 0) return damaged;  // expiry before issue

    PermitStatus status = permitStatusFromString(f[7]);
    if (enumName(status) != f[7]) return damaged;  // unknown status name

    return ParkingPermit(permitId, f[1], ownerId, f[3], f[4], f[5], f[6],
                         status, f[8]);
}

bool ParkingPermit::isValidPermitType(const std::string& type) {
    return type == TYPE_SEMESTER || type == TYPE_ACADEMIC_YEAR;
}

int ParkingPermit::monthsForType(const std::string& type) {
    if (type == TYPE_SEMESTER) return SEMESTER_MONTHS;
    if (type == TYPE_ACADEMIC_YEAR) return ACADEMIC_YEAR_MONTHS;
    return 0;
}
