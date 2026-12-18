// models/User.cpp (Member A, FR1 / NFR3 / NFR5): implements the login rules. Passwords are
// compared by SHA-256 hash (util/Hash.h); 3 wrong attempts lock the account for LOCK_MINUTES.
// Called by AuthController and serialised by UserRepository through toCsv().
#include "models/User.h"
#include "util/Hash.h"
#include <cstdio>
#include <string>

namespace {
// Days between 1970-01-01 and y-m-d in the proleptic Gregorian calendar. Pure arithmetic,
// so the result never depends on the machine's time zone or daylight saving rules.
long long daysFromCivil(int y, int m, int d) {
    y -= (m <= 2);
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = static_cast<unsigned>((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

// Inverse of daysFromCivil.
void civilFromDays(long long z, int& y, int& m, int& d) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(static_cast<long long>(yoe) + era * 400 + (m <= 2));
}
} // namespace

User::User(int userId, const std::string& name, const std::string& email,
           const std::string& passwordHash, int failedAttempts,
           bool isLocked, const std::string& lockedUntil)
    : userId_(userId),
      name_(name),
      email_(email),
      passwordHash_(passwordHash),
      failedAttempts_(failedAttempts),
      isLocked_(isLocked),
      lockedUntil_(lockedUntil),
      isLoggedIn_(false) {}

bool User::canReviewPermits() const { return false; }
bool User::canRecordViolations() const { return false; }

bool User::isLoggedIn() const { return isLoggedIn_; }
bool User::isLocked() const { return isLocked_; }
int User::getUserId() const { return userId_; }
int User::getFailedAttempts() const { return failedAttempts_; }
std::string User::getName() const { return name_; }
std::string User::getEmail() const { return email_; }
std::string User::getPasswordHash() const { return passwordHash_; }
std::string User::getId() const { return std::to_string(userId_); }

// Locked and not yet expired -> refuse. Expired -> unlock, then check the password.
// 3 wrong passwords lock the account for LOCK_MINUTES. "YYYY-MM-DD HH:MM" strings
// compare correctly as plain text because the format is fixed-width.
bool User::login(const std::string& password, const std::string& dateTime)
{
    if (isLocked_) {
        if (dateTime < lockedUntil_) return false;
        unlockAccount();
    }
    if (hashPassword(password) == passwordHash_) {
        failedAttempts_ = 0;
        isLoggedIn_ = true;
        return true;
    }
    ++failedAttempts_;
    if (failedAttempts_ >= MAX_FAILED_ATTEMPTS) {
        std::string until = addMinutes(dateTime, LOCK_MINUTES);
        // addMinutes returns its input unchanged when dateTime is malformed. Fail closed:
        // keep the account locked (until an administrator unlocks it) instead of skipping the lock.
        if (until == dateTime) until = "9999-12-31 23:59";
        lockAccount(until);
    }
    return false;
}

bool User::logout()
{
    if (!isLoggedIn_) return false;
    isLoggedIn_ = false;
    return true;
}

bool User::lockAccount(const std::string& until)
{
    if (until.empty()) return false;
    isLocked_ = true;
    lockedUntil_ = until;
    isLoggedIn_ = false;
    return true;
}

bool User::unlockAccount()
{
    const bool changed = isLocked_ || failedAttempts_ != 0 || !lockedUntil_.empty();
    isLocked_ = false;
    failedAttempts_ = 0;
    lockedUntil_.clear();
    return changed;
}

// isLoggedIn_ is intentionally not saved. lockedUntil_ may be empty, so the
// reader must keep empty fields (see Vehicle.cpp splitFields for the pattern).
std::string User::toCsv() const
{
    return std::to_string(userId_) + "," +
           enumName(getRole()) + "," +
           name_ + "," +
           email_ + "," +
           passwordHash_ + "," +
           std::to_string(failedAttempts_) + "," +
           (isLocked_ ? "1" : "0") + "," +
           lockedUntil_ + "," +
           extraFields();
}

// "YYYY-MM-DD HH:MM" + minutes. On a bad format returns the input unchanged.
std::string User::addMinutes(const std::string& dateTime, int minutes)
{
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    if (dateTime.size() != 16 ||
        std::sscanf(dateTime.c_str(), "%4d-%2d-%2d %2d:%2d", &y, &mo, &d, &h, &mi) != 5 ||
        mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 23 || mi < 0 || mi > 59) {
        return dateTime;
    }
    // Work in whole minutes since 1970 so hour/day/month/year overflow is handled exactly.
    long long total = daysFromCivil(y, mo, d) * 1440LL + h * 60 + mi + minutes;
    long long days = total / 1440;
    long long rem = total % 1440;
    if (rem < 0) { rem += 1440; --days; }
    civilFromDays(days, y, mo, d);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d",
                  y, mo, d, static_cast<int>(rem / 60), static_cast<int>(rem % 60));
    return std::string(buf);
}
