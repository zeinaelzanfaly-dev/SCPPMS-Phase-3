// controllers/AuthController.cpp (Member A, FR1 / NFR5): implements login (3-strike lock, saved after every
// attempt) and logout. Reads the clock only here, so models stay pure; never prints or reads input.
#include "controllers/AuthController.h"

#include <ctime>
#include <string>

namespace {
// Current local time as "YYYY-MM-DD HH:MM" (the fixed-width format User::login expects).
// If the clock cannot be read, returns a valid date far in the past, so a lock is never lifted by mistake.
std::string currentDateTime() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0) {
        return "1970-01-01 00:00";
    }
#else
    if (localtime_r(&now, &local) == nullptr) {
        return "1970-01-01 00:00";
    }
#endif
    char buf[32];
    if (std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", &local) == 0) {
        return "1970-01-01 00:00";
    }
    return std::string(buf);
}
} // namespace

/*Creates the controller and connects it to the repository that holds all user accounts.*/
AuthController::AuthController(UserRepository& users)
    : users_(users) {
}

/*Checks an email (or username) and password and logs the user in if they are correct.
Uses the current time. Same behaviour as the overload below; see it for the steps.*/
LoginStatus AuthController::login(const std::string& email,
                                  const std::string& password,
                                  User*& loggedIn) {
    return login(email, password, loggedIn, currentDateTime());
}

/*Same check with an explicit time (used by tests that need a fixed clock).
First it looks the user up (UnknownUser if not found). Then it asks the user to check the
password: if correct the user is logged in (Success); if wrong, the failed attempt is
counted, and on reaching the limit the account becomes locked (AccountLocked), otherwise
WrongPassword is returned. The lock check lives inside User::login, so a lock that has run
out is lifted there; refusing locked accounts here would keep them locked forever.
After any attempt the repository is saved so counters and locks are not lost.
'loggedIn' is only set to a user when the result is Success.*/
LoginStatus AuthController::login(const std::string& email,
                                  const std::string& password,
                                  User*& loggedIn,
                                  const std::string& dateTime) {
    loggedIn = nullptr;
    User* user = users_.findByLogin(email);
    if (user == nullptr) {
        return LoginStatus::UnknownUser;
    }
    const bool accepted = user->login(password, dateTime);
    users_.save();
    if (accepted) {
        loggedIn = user;
        return LoginStatus::Success;
    }
    if (user->isLocked()) {
        return LoginStatus::AccountLocked;
    }
    return LoginStatus::WrongPassword;
}

/*Ends the session of the given user, so they are no longer treated as logged in.*/
void AuthController::logout(User& user) {
    user.logout();
}
