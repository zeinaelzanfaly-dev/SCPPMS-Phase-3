/*AuthController is the part of the program that logs users in and out. It decides whether
an email and password are accepted, and tells the caller why not (unknown user, wrong
password, or locked account). It never prints or reads input; the login screen does that.*/

#pragma once

#include <string>
#include "models/User.h"
#include "repositories/UserRepository.h"

/*The possible results of a login attempt:
Success = logged in, UnknownUser = no account with that email or username,
WrongPassword = account exists but the password is wrong,
AccountLocked = account is locked (too many wrong attempts), so login is refused.*/
enum class LoginStatus { Success, UnknownUser, WrongPassword, AccountLocked };

class AuthController
{
private:
    //The repository that stores all user accounts; used to find users and to save changes such as failed-attempt counters and locks.
    UserRepository& users_;

public:
    /*constructor: takes the repository that holds all user accounts. The controller does not
    own the repository, so it must stay alive as long as the controller is used.*/
    explicit AuthC// controllers/AuthController.h (Member A, FR1 / NFR5): login and logout use case. Declares LoginStatus.
// Uses UserRepository to find users and save lock state; called by AuthView (login screen) and main.cpp.
/*AuthController is the part of the program that logs users in and out. It decides whether
an email and password are accepted, and tells the caller why not (unknown user, wrong
password, or locked account). It never prints or reads input; the login screen does that.*/
#pragma once
#include <string>
#include "models/User.h"
#include "repositories/UserRepository.h"
/*The possible results of a login attempt:
Success = logged in, UnknownUser = no account with that email or username,
WrongPassword = account exists but the password is wrong,
AccountLocked = account is locked (too many wrong attempts), so login is refused.*/
enum class LoginStatus { Success, UnknownUser, WrongPassword, AccountLocked };
class AuthController
{
private:
    //The repository that stores all user accounts; used to find users and to save changes such as failed-attempt counters and locks.
    UserRepository& users_;
public:
    /*constructor: takes the repository that holds all user accounts. The controller does not
    own the repository, so it must stay alive as long as the controller is used.*/
    explicit AuthController(UserRepository& users);
    /*Tries to log in the user whose email (or username before @) is given. Returns the result
    as a LoginStatus. On Success, loggedIn points to the user that is now logged in; in every
    other case loggedIn is set to nullptr. Wrong passwords are counted and the account locks
    after User::MAX_FAILED_ATTEMPTS wrong attempts; the result is saved so the lock survives
    a restart.*/
    LoginStatus login(const std::string& email, const std::string& password, User*& loggedIn);
    /*Same as above, but the caller supplies the time ("YYYY-MM-DD HH:MM") instead of the
    system clock, so lock expiry can be tested with fixed times. The 3-argument version
    calls this one with the current time.*/
    LoginStatus login(const std::string& email, const std::string& password, User*& loggedIn,
                      const std::string& dateTime);
    //Logs the given user out, ending their session.
    void logout(User& user);
};ontroller(UserRepository& users);

    /*Tries to log in the user whose email (or username before @) is given. Returns the result
    as a LoginStatus. On Success, loggedIn points to the user that is now logged in; in every
    other case loggedIn is set to nullptr. Wrong passwords are counted and the account locks
    after User::MAX_FAILED_ATTEMPTS wrong attempts; the result is saved so the lock survives
    a restart.*/
    LoginStatus login(const std::string& email, const std::string& password, User*& loggedIn);

    //Logs the given user out, ending their session.
    void logout(User& user);
};

