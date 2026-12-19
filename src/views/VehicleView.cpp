// src/views/VehicleView.cpp � Implements the console UI screens and menu loop for vehicle management.
// Delegates all validation and storage rules to VehicleController; ownerId is never read from user input.
// Member A, FR2: the only vehicle code that uses cin/cout. Called from main.cpp (Member C) via runVehicleMenu.

#include "views/VehicleView.h"

#include <cctype>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "controllers/VehicleController.h"
#include "models/Vehicle.h"

namespace vehicle_view {

// Reads a full line after printing label, skipping leading whitespace left by prior numeric input.
// skipBlankLines is true only for the first prompt of a screen: it skips the newline left by the menu
// choice. Later prompts read exactly one line, so pressing Enter leaves an optional field empty.
// Leading and trailing spaces are removed so " 234abc" and "234abc" are the same plate.
static std::string readLine(const std::string& label, bool skipBlankLines = false) {
    std::cout << label;
    if (skipBlankLines) {
        std::cin >> std::ws;
    }
    std::string input;
    std::getline(std::cin, input);
    while (!input.empty() && std::isspace(static_cast<unsigned char>(input.back()))) {
        input.pop_back();
    }
    std::size_t first = 0;
    while (first < input.size() && std::isspace(static_cast<unsigned char>(input[first]))) {
        ++first;
    }
    return input.substr(first);
}

// Prompts for vehicle fields, submits a Vehicle tied to ownerId, and prints the registration outcome.
void registerVehicleScreen(VehicleController& controller, int ownerId) {
    std::cout << "\n=== Register Vehicle ===\n";

    // Prompt only for vehicle attributes; ownerId comes from the authenticated session.
    const std::string plate = readLine("License plate: ", true);
    std::string type = readLine("Vehicle type (e.g., Sedan, SUV): ");
    // Same spelling for every vehicle: "sedan", "SEDAN" and "Sedan" are all stored as "Sedan".
    for (std::size_t i = 0; i < type.size(); ++i) {
        type[i] = static_cast<char>(i == 0 ? std::toupper(static_cast<unsigned char>(type[i]))
                                           : std::tolower(static_cast<unsigned char>(type[i])));
    }
    const std::string color = readLine("Color (optional): ");
    const std::string model = readLine("Model (optional): ");

    Vehicle vehicle(plate, type, ownerId, color, model);
    const RegisterResult result = controller.registerVehicle(vehicle);

    switch (result) {
        case RegisterResult::Success:
            // Exact required string for AT-02 and contract checks.
            std::cout << "Vehicle registered successfully\n";
            break;
        case RegisterResult::MissingFields:
            std::cout << "Registration failed: required fields are missing or invalid.\n";
            break;
        case RegisterResult::DuplicatePlate:
            std::cout << "Registration failed: a vehicle with this plate is already registered.\n";
            break;
        case RegisterResult::LimitReached:
            std::cout << "Registration failed: maximum vehicle limit ("
                      << VehicleController::MAX_VEHICLES_PER_USER
                      << ") reached.\n";
            break;
    }
}

// Fetches vehicles owned by ownerId and prints a numbered summary, or "No vehicles registered".
void listMyVehiclesScreen(VehicleController& controller, int ownerId) {
    std::cout << "\n=== My Vehicles ===\n";

    const std::vector<Vehicle> vehicles = controller.getVehiclesOf(ownerId);
    if (vehicles.empty()) {
        std::cout << "No vehicles registered\n";
        return;
    }

    for (std::size_t i = 0; i < vehicles.size(); ++i) {
        const Vehicle& v = vehicles[i];
        std::cout << (i + 1) << ". "
                  << "Plate: " << v.getPlateNumber()
                  << " | Type: " << v.getVehicleType()
                  << " | Color: " << (v.getColor().empty() ? "-" : v.getColor())
                  << " | Model: " << (v.getModel().empty() ? "-" : v.getModel()) << "\n";
    }
}

// Loops the vehicle menu (register, list, back), recovers from non-numeric input, and returns on 0.
// Also returns when input ends (end of file), so the loop can never spin forever.
void runVehicleMenu(VehicleController& controller, int ownerId) {
    while (true) {
        std::cout << "\n=== Vehicle Menu ===\n";
        std::cout << "1. Register Vehicle\n";
        std::cout << "2. List My Vehicles\n";
        std::cout << "0. Back\n";
        std::cout << "Choice: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                return;
            }
            // Clear stream error state and discard invalid token to avoid an infinite loop.
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice.\n";
            continue;
        }
        // Drop the rest of the line so the next screen starts on a fresh line.
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                registerVehicleScreen(controller, ownerId);
                break;
            case 2:
                listMyVehiclesScreen(controller, ownerId);
                break;
            case 0:
                return;
            default:
                std::cout << "Invalid choice.\n";
                break;
        }
    }
}

} // namespace vehicle_view
