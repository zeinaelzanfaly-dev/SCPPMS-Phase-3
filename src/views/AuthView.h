// views/AuthView.h (Member A, FR1): login screen declaration. Console input/output only;
// depends on AuthController alone. main.cpp (Member C) calls loginScreen before the main menu.
#pragma once

class User;
class AuthController;

namespace auth_view {

// Prompts for login credentials and returns the authenticated User*, or nullptr on failure.
User* loginScreen(AuthController& auth);

}
