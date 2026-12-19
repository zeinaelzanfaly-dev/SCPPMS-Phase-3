#ifndef ENFORCEMENT_VIEW_H
#define ENFORCEMENT_VIEW_H

#include "controllers/EnforcementController.h"
#include "models/User.h"
#include "models/Enums.h"
#include "repositories/IRepository.h"

// EnforcementView: the console screens for violations and fines (FR7 + FR8)
// This is the only place of the enforcement module that prints text and reads the user types.
// It asks questions, calls EnforcementController, and turns each into a clear message.
// It makes no decisions itself.

namespace enforcement_view {

    // Officer or administrator records a violation and sees the fine that was created.
    void recordViolationScreen(EnforcementController& controller, const User& officer);

    // Anyone searches violations by plate and date range. An empty answer means "any".
    void searchViolationsScreen(EnforcementController& controller, const User& user);

    // Administrator changes the fine amount for a violation type.
    void editPenaltyScreen(EnforcementController& controller, const User& admin);

    // A user sees their own fines.
    void listMyFinesScreen(const EnforcementController& controller, const User& user);

    // The enforcement menu. The menu items shown depend on the user's role.
// This is the one function main.cpp calls.
    void runEnforcementMenu(EnforcementController& controller, const User& user);
    
}   //namespace enforcement_view

#endif //ENFORCEMENT_VIEW_H