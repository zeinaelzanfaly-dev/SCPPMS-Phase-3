// controllers/AuthController.h (Member A, FR1 / NFR5): login (3-strike lock) and logout.
// Never prints or reads input; views call these methods and show the result.
#pragma once

#include <string>

#include "models/User.h"
#include "repositories/UserRepository.h"

// Result of a login attempt (the contract defines this enum in the controller header).
enum class LoginStatus { Success, UnknownUser, WrongPassword, AccountLocked };

class AuthController {
public:
    // Connects the controller to the repository that holds all user accounts.
    explicit AuthController(UserRepository& users);

    // Contract signature. Uses the current clock.
    LoginStatus login(const std::string& email,
                      const std::string& password,
                      User*& loggedIn);

    // Same check with an explicit "YYYY-MM-DD HH:MM" time (for tests that need a fixed clock).
    LoginStatus login(const std::string& email,
                      const std::string& password,
                      User*& loggedIn,
                      const std::string& dateTime);

    // Ends the session of the given user.
    void logout(User& user);

private:
    UserRepository& users_;
};
