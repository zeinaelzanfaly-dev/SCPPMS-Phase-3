#ifndef ENUMS_H
#define ENUMS_H

#include <string>

// Shared enums for the whole project (owner: Member B).
// Every enum has two helpers so it can be saved to and loaded from CSV:
//   enumName(value)        -> text such as "PendingReview"
//   xxxFromString(text)    -> the value again

enum class UserRole { Student, Faculty, Security, Administrator };

enum class PermitStatus { PendingReview, Active, Rejected, Suspended, Expired };

enum class FineStatus { FineIssued, UnderAppeal, Paid, Cancelled };

enum class ViolationType { ExpiredPermit, NoPermit, WrongLot, Overstay };

enum class LotStatus { Available, Full, Closed };

// ---------- enum -> text (one overloaded enumName for every enum) ----------

inline std::string enumName(UserRole r) {
    switch (r) {
        case UserRole::Student:       return "Student";
        case UserRole::Faculty:       return "Faculty";
        case UserRole::Security:      return "Security";
        case UserRole::Administrator: return "Administrator";
    }
    return "Student";
}

inline std::string enumName(PermitStatus s) {
    switch (s) {
        case PermitStatus::PendingReview: return "PendingReview";
        case PermitStatus::Active:        return "Active";
        case PermitStatus::Rejected:      return "Rejected";
        case PermitStatus::Suspended:     return "Suspended";
        case PermitStatus::Expired:       return "Expired";
    }
    return "PendingReview";
}

inline std::string enumName(FineStatus s) {
    switch (s) {
        case FineStatus::FineIssued:  return "FineIssued";
        case FineStatus::UnderAppeal: return "UnderAppeal";
        case FineStatus::Paid:        return "Paid";
        case FineStatus::Cancelled:   return "Cancelled";
    }
    return "FineIssued";
}

inline std::string enumName(ViolationType t) {
    switch (t) {
        case ViolationType::ExpiredPermit: return "ExpiredPermit";
        case ViolationType::NoPermit:      return "NoPermit";
        case ViolationType::WrongLot:      return "WrongLot";
        case ViolationType::Overstay:      return "Overstay";
    }
    return "ExpiredPermit";
}

inline std::string enumName(LotStatus s) {
    switch (s) {
        case LotStatus::Available: return "Available";
        case LotStatus::Full:      return "Full";
        case LotStatus::Closed:    return "Closed";
    }
    return "Available";
}

// ---------- text -> enum ----------
// Input safety rule: these never throw. If the text is not a known name
// (for example a damaged CSV line) they return the FIRST value of the enum,
// the same safe default every time.

inline UserRole userRoleFromString(const std::string& text) {
    if (text == "Student")       return UserRole::Student;
    if (text == "Faculty")       return UserRole::Faculty;
    if (text == "Security")      return UserRole::Security;
    if (text == "Administrator") return UserRole::Administrator;
    return UserRole::Student;
}

inline PermitStatus permitStatusFromString(const std::string& text) {
    if (text == "PendingReview") return PermitStatus::PendingReview;
    if (text == "Active")        return PermitStatus::Active;
    if (text == "Rejected")      return PermitStatus::Rejected;
    if (text == "Suspended")     return PermitStatus::Suspended;
    if (text == "Expired")       return PermitStatus::Expired;
    return PermitStatus::PendingReview;
}

inline FineStatus fineStatusFromString(const std::string& text) {
    if (text == "FineIssued")  return FineStatus::FineIssued;
    if (text == "UnderAppeal") return FineStatus::UnderAppeal;
    if (text == "Paid")        return FineStatus::Paid;
    if (text == "Cancelled")   return FineStatus::Cancelled;
    return FineStatus::FineIssued;
}

inline ViolationType violationTypeFromString(const std::string& text) {
    if (text == "ExpiredPermit") return ViolationType::ExpiredPermit;
    if (text == "NoPermit")      return ViolationType::NoPermit;
    if (text == "WrongLot")      return ViolationType::WrongLot;
    if (text == "Overstay")      return ViolationType::Overstay;
    return ViolationType::ExpiredPermit;
}

inline LotStatus lotStatusFromString(const std::string& text) {
    if (text == "Available") return LotStatus::Available;
    if (text == "Full")      return LotStatus::Full;
    if (text == "Closed")    return LotStatus::Closed;
    return LotStatus::Available;
}

#endif
