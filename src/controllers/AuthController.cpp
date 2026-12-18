// controllers/AuthController.cpp (Member A, FR1 / NFR5): implements login (3-strike lock, saved after every
// attempt) and logout. Reads the clock only here, so models stay pure; never prints or reads input.
#include "controllers/AuthController.h"

#include <ctime>

namespace {
// Current local time as "YYYY-MM-DD HH:MM" (the fixed-width format User::login expects).
std::string currentDateTime() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now); // the console app is single-threaded
    if (local == nullptr) {
        return "";
    }
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", local);
    return std::string(buf);
}
} // namespace
/*Creates the controller and connects it to the repository that holds all user accounts.*/
AuthController::AuthController(UserRepository& users)
    : users_(users) {
}
/*Checks an email (or username) and password and logs the user in if they are correct.
First it looks the user up (UnknownUser if not found) and refuses locked accounts
(AccountLocked). Then it asks the user to check the password: if correct the user is
logged in (Success); if wrong, the failed attempt is counted, and on reaching the limit
the account becomes locked (AccountLocked), otherwise WrongPassword is returned. After
any attempt that changes the account, the repository is saved so counters and locks are
not lost. 'loggedIn' is only set to a user when the result is Success.*/
LoginStatus AuthController::login(const std::string& email,
                                  const std::string& password,
                                  User*& loggedIn) {
    return login(email, password, loggedIn, currentDateTime());
}

/*Same steps as above with an explicit time. The lock check lives inside User::login, so a
lock that has run out is lifted there; refusing locked accounts here would keep them locked
forever.*/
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
