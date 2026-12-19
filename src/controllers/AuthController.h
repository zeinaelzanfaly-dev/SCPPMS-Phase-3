/*AuthController is the part of the program that logs users in and out. It decides whether
an email and password are accepted, and tells the caller why not (unknown user, wrong
password, or locked account). It never prints or reads input; the login screen does that.*/

#pragma once

#include <string>
#include "models/User.h"
#include "repositories/UserRepository.h"

enum class LoginStatus { Success, UnknownUser, WrongPassword, AccountLocked };

class AuthController {
public:
    explicit AuthController(UserRepository& users);

    LoginStatus login(const std::string& email,
                      const std::string& password,
                      User*& loggedIn);
    void logout(User& user);

private:
    UserRepository& users_;
};
