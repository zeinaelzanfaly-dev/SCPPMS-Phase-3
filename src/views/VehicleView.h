// views/VehicleView.h (Member A, FR2): vehicle screens declaration. Console input/output only;
// depends on VehicleController alone. main.cpp (Member C) calls runVehicleMenu for the logged-in user.
#pragma once

#include "controllers/VehicleController.h"

namespace vehicle_view {

// Prompts for plate, type, color, and model, then displays the registration result.
void registerVehicleScreen(VehicleController& controller, int ownerId);

// Prints the vehicles owned by ownerId, or "No vehicles registered" if none exist.
void listMyVehiclesScreen(VehicleController& controller, int ownerId);

// Runs the vehicle menu loop (register, list, back) for the logged-in user.
void runVehicleMenu(VehicleController& controller, int ownerId);

} // namespace vehicle_view
