#include <string>

#include "SeedData.h"
#include "controllers/AuthController.h"
#include "controllers/EnforcementController.h"
#include "controllers/GateController.h"
#include "controllers/LotController.h"
#include "controllers/PermitController.h"
#include "controllers/VehicleController.h"
#include "models/Enums.h"
#include "models/Fine.h"
#include "models/ParkingLot.h"
#include "models/ParkingPermit.h"
#include "models/PenaltyTable.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "models/Violation.h"
#include "repositories/CsvRepository.h"
#include "repositories/UserRepository.h"
#include "views/AuthView.h"
#include "views/ConsoleView.h"
#include "views/EnforcementView.h"
#include "views/LotView.h"
#include "views/PermitView.h"
#include "views/VehicleView.h"

int main() {
    // Repositories (CSV storage per constraint C1)
    UserRepository users("data/users.csv");
    CsvRepository<Vehicle> vehicles("data/vehicles.csv");
    CsvRepository<ParkingPermit> permits("data/permits.csv");
    CsvRepository<ParkingLot> lots("data/lots.csv");
    CsvRepository<Violation> violations("data/violations.csv");
    CsvRepository<Fine> fines("data/fines.csv");
    PenaltyTable penaltyTable;

    // Seed initial campus lots if data/lots.csv is empty
    seed_data::seedLots(lots);

    // Controllers (Dependency Inversion via IRepository<T>&)
    AuthController authController(users);
    VehicleController vehicleController(vehicles);
    PermitController permitController(permits, vehicles);
    LotController lotController(lots);
    GateController gateController(permits, lots);
    EnforcementController enforcementController(violations, fines, vehicles, penaltyTable);

    // Demo login prompt
    console::header("Smart Campus Parking & Permit Management System");
    console::line("Demo logins: student_2025/Pass@2025, faculty_1/Faculty@1, "
                  "officer_1/Officer@1, admin_1/Admin@1");

    User* currentUser = nullptr;
    while (true) {
        console::header("Main Menu");
        if (currentUser == nullptr) {
            console::line("1. Login");
            console::line("2. View Live Parking Availability");
            console::line("0. Exit");

            const int choice = console::promptInt("Select option", 0, 2);
            if (choice == 0) {
                console::line("Goodbye.");
                return 0;
            }
            if (choice == 1) {
                currentUser = auth_view::loginScreen(authController);
            } else if (choice == 2) {
                lot_view::showAvailabilityScreen(lotController);
            }
            continue;
        }

        const bool isAdmin = (currentUser->getRole() == UserRole::Administrator);
        const bool isSecurity = (currentUser->getRole() == UserRole::Security);

        console::line("Signed in as: " + currentUser->getName() +
                      " (" + enumName(currentUser->getRole()) + ")");
        console::line("1. Register Vehicle");
        console::line("2. View My Vehicles");
        console::line("3. Permits Menu");
        console::line("4. Lots & Gate Menu");
        if (isAdmin || isSecurity) {
            console::line("5. Violations & Fines Menu");
        }
        console::line("9. Logout");
        console::line("0. Exit");

        const int choice = console::promptInt("Select option", 0, 9);
        if (choice == 0) {
            authController.logout(*currentUser);
            console::line("Goodbye.");
            return 0;
        }

        switch (choice) {
            case 1:
                vehicle_view::registerVehicleScreen(vehicleController, *currentUser);
                break;
            case 2:
                vehicle_view::listMyVehiclesScreen(vehicleController, *currentUser);
                break;
            case 3:
                permit_view::runPermitMenu(permitController, *currentUser);
                break;
            case 4:
                lot_view::runLotMenu(lotController, gateController, isAdmin);
                break;
            case 5:
                if (isAdmin || isSecurity) {
                    enforcement_view::runEnforcementMenu(enforcementController, *currentUser);
                } else {
                    console::line("Access denied: Security or Administrator role required.");
                }
                break;
            case 9:
                authController.logout(*currentUser);
                currentUser = nullptr;
                console::line("Logged out.");
                break;
            default:
                console::line("Invalid option. Please try again.");
                break;
        }
    }
}
