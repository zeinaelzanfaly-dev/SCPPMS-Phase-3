// views/AuthView.cpp (Member A, FR1): the login screen. Reads the email/username and password, passes
// them to AuthController and prints one generic message for unknown user or wrong password.
#include "views/AuthView.h"

#include <iostream>
#include <string>

#include "controllers/AuthController.h"
#include "models/User.h"

namespace auth_view {

// Prompts for login credentials, delegates authentication to AuthController, and prints status messages.
User* loginScreen(AuthController& auth) {
    std::string identifier;
    std::string password;

    std::cout << "=== Login ===\n";
    std::cout << "Email or username: ";
    if (!std::getline(std::cin >> std::ws, identifier)) {
        return nullptr; // input closed (end of file): nothing to log in with
    }
    std::cout << "Password: ";
    if (!std::getline(std::cin, password)) {
        return nullptr;
    }

    User* loggedIn = nullptr;
    const LoginStatus status = auth.login(identifier, password, loggedIn);

    switch (status) {
        case LoginStatus::Success:
            return loggedIn;
        case LoginStatus::UnknownUser:
        case LoginStatus::WrongPassword:
            std::cout << "Invalid login or password\n";
            return nullptr;
        case LoginStatus::AccountLocked:
            std::cout << "Account locked. Try again later\n";
            return nullptr;
    }
    return nullptr;
}

}
