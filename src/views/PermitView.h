#ifndef PERMIT_VIEW_H
#define PERMIT_VIEW_H

#include "controllers/PermitController.h"
#include "models/User.h"

// Screens for the permit module. This is the only permit code that uses
// cin and cout. Every question is asked again on bad input (empty text, not
// a number, number out of range) and typing 'back' leaves a text question.
// If the input ends (Ctrl+D / Ctrl+Z) the screen simply returns.
namespace permit_view {

// Asks for plate and permit type, then submits the application.
void applyForPermitScreen(PermitController& controller, const User& applicant);

// Lists the permits waiting for review and lets an administrator approve or
// reject them one by one.
void reviewPermitsScreen(PermitController& controller, const User& admin);

// Shows every permit of the logged-in user.
void listMyPermitsScreen(const PermitController& controller, const User& user);

// The permit menu. main.cpp only calls this one function.
void runPermitMenu(PermitController& controller, const User& currentUser);

}  // namespace permit_view

#endif
