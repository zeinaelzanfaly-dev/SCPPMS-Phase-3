#ifndef PARKING_PERMIT_H
#define PARKING_PERMIT_H

#include <cstddef>
#include <string>

#include "models/Enums.h"

// A permit that lets one vehicle park. It owns its state rules: every method
// that changes the status returns true if the change happened and false if
// that change is not allowed (the permit then stays exactly as it was).
//
// Status flow:
//   PendingReview --approve--> Active --suspend--> Suspended --reinstate--> Active
//   PendingReview --reject---> Rejected
//   Active or Suspended --markExpired--> Expired
//   Active/Expired and past its date --renew--> PendingReview (new dates)
//
// lotId_ empty means "valid in every lot"; a value means "only that lot".
class ParkingPermit {
public:
    static constexpr const char* TYPE_SEMESTER = "Semester";
    static constexpr const char* TYPE_ACADEMIC_YEAR = "AcademicYear";
    static constexpr int SEMESTER_MONTHS = 4;
    static constexpr int ACADEMIC_YEAR_MONTHS = 10;
    static constexpr std::size_t FIELD_COUNT = 9;  // fields in one CSV line

    // Parameters are in CSV order. Text is cleaned (no commas / line breaks).
    ParkingPermit(int permitId, const std::string& plateNumber, int ownerId,
                  const std::string& permitType, const std::string& issueDate,
                  const std::string& expiryDate, const std::string& lotId,
                  PermitStatus status, const std::string& rejectReason);

    ParkingPermit(const ParkingPermit&) = default;
    ParkingPermit& operator=(const ParkingPermit&) = default;
    virtual ~ParkingPermit() = default;

    int getPermitId() const;
    std::string getPlateNumber() const;
    int getOwnerId() const;
    std::string getPermitType() const;
    std::string getIssueDate() const;
    std::string getExpiryDate() const;
    std::string getLotId() const;
    PermitStatus getStatus() const;
    std::string getRejectReason() const;

    // Repository id. Empty ("") means "damaged item" (see fromCsv).
    std::string getId() const;

    // ---- state changes (false = not allowed, nothing changed) ----
    bool approve();                             // PendingReview -> Active
    bool reject(const std::string& reason);     // PendingReview -> Rejected, reason required
    bool suspend();                             // Active -> Suspended
    bool reinstate();                           // Suspended -> Active
    bool markExpired();                         // Active/Suspended -> Expired
    // New type and new dates counted from `today`; goes back to PendingReview
    // so an administrator approves the renewal. Only for Active/Expired
    // permits whose date has passed.
    virtual bool renew(const std::string& newType, const std::string& today);

    // ---- questions ----
    // True if the status is Expired or the expiry date is before `today`.
    // The expiry day itself still counts as valid. Bad dates count as expired.
    bool isExpired(const std::string& today) const;
    // Active, not expired, and (no lot restriction or the same lot).
    bool isValid(const std::string& lotId, const std::string& today) const;

    // ---- saving ----
    virtual std::string toCsv() const;
    // Exact inverse of toCsv. A damaged line never throws: it gives a permit
    // whose getId() is "" and CsvRepository skips those.
    static ParkingPermit fromCsv(const std::string& line);

    // ---- permit types ----
    static bool isValidPermitType(const std::string& type);  // "Semester" or "AcademicYear"
    static int monthsForType(const std::string& type);       // 4, 10, or 0 if unknown

private:
    int permitId_;
    std::string plateNumber_;
    int ownerId_;
    std::string permitType_;
    std::string issueDate_;
    std::string expiryDate_;
    std::string lotId_;
    PermitStatus status_;
    std::string rejectReason_;
};

#endif
