#include <string>

// Seed helpers (e.g., initial lot population on empty storage)
#include "SeedData.h"

// Domain controllers
#include "controllers/AuthController.h"
#include "controllers/EnforcementController.h"
#include "controllers/GateController.h"
#include "controllers/LotController.h"
#include "controllers/PermitController.h"
#include "controllers/VehicleController.h"

// Domain models and enums
#include "models/Enums.h"
#include "models/Fine.h"
#include "models/ParkingLot.h"
#include "models/ParkingPermit.h"
#include "models/PenaltyTable.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "models/Violation.h"

// Persistence repositories
#include "repositories/CsvRepository.h"
#include "repositories/UserRepository.h"

// Console UI views and menus
#include "views/AuthView.h"
#include "views/ConsoleView.h"
#include "views/EnforcementView.h"
#include "views/LotView.h"
#include "views/PermitView.h"
#include "views/VehicleView.h"

int main() {
    // Repositories: load and persist CSV-backed records (constraint C1)
    UserRepository users("data/users.csv");
    CsvRepository<Vehicle> vehicles("data/vehicles.csv");
    CsvRepository<ParkingPermit> permits("data/permits.csv");
    CsvRepository<ParkingLot> lots("data/lots.csv");
    CsvRepository<Violation> violations("data/violations.csv");
    CsvRepository<Fine> fines("data/fines.csv");

    // Holds default/runtime penalty amounts per ViolationType
    PenaltyTable penaltyTable;

    // Seed initial campus lots if data/lots.csv has no records yet
    seed_data::seedLots(lots);

    // Create the demo accounts that are missing (a fresh clone has no data/users.csv)
    seed_data::seedUsers(users);

    // Controllers: coordinate business rules via repository references (DIP)
    AuthController authController(users);
    VehicleController vehicleController(vehicles);
    PermitController permitController(permits, vehicles);
    LotController lotController(lots);
    GateController gateController(permits, lots);
    EnforcementController enforcementController(violations, fines, vehicles, penaltyTable);

    // Startup banner and sample credentials for quick manual testing
    console::header("Smart Campus Parking & Permit Management System");
    console::line("Demo logins: student_2025/Pass@2025, faculty_1/Faculty@1, "
                  "officer_1/Officer@1, admin_1/Admin@1");

    // Tracks the active session; nullptr means logged out
    User* currentUser = nullptr;

    while (true) {
        console::header("Main Menu");

        // Unauthenticated menu: public availability view or login
        if (currentUser == nullptr) {
            console::line("1. Login");
            console::line("2. View Live Parking Availability");
            console::line("0. Exit");

            // promptInt validates range and re-prompts on invalid input
            const int choice = console::promptInt("Select option", 0, 2);
            if (choice == 0) {
                console::line("Goodbye.");
                return 0;
            }
            if (choice == 1) {
                // Returns pointer to authenticated User, or nullptr on failure
                currentUser = auth_view::loginScreen(authController);
            } else if (choice == 2) {
                // Read-only live lot occupancy view
                lot_view::showAvailabilityScreen(lotController);
            }
            continue;
        }

        // Cached role flags used by LotView (and kept for clarity)
        const bool isAdmin = (currentUser->getRole() == UserRole::Administrator);

        console::line("Signed in as: " + currentUser->getName() +
                      " (" + enumName(currentUser->getRole()) + ")");
        console::line("1. Register Vehicle");
        console::line("2. View My Vehicles");
        console::line("3. Permits Menu");
        console::line("4. Lots & Gate Menu");
        // Shown to all signed-in users so students/faculty can open "My Fines",
        // while officers see record/search and admins see search/edit penalty.
        console::line("5. Violations & Fines Menu");
        console::line("6. Logout");
        console::line("0. Exit");

        const int choice = console::promptInt("Select option", 0, 6);
        if (choice == 0) {
            // End session cleanly before exiting the application
            authController.logout(*currentUser);
            console::line("Goodbye.");
            return 0;
        }

        switch (choice) {
            case 1:
                // Register a new vehicle under the signed-in user
                vehicle_view::registerVehicleScreen(vehicleController, currentUser->getUserId());
                break;
            case 2:
                // List vehicles owned by the signed-in user
                vehicle_view::listMyVehiclesScreen(vehicleController, currentUser->getUserId());
                break;
            case 3:
                // Permit application, renewal, and status workflows
                permit_view::runPermitMenu(permitController, *currentUser);
                break;
            case 4:
                // Lot occupancy and gate entry controls (admin gets management actions)
                lot_view::runLotMenu(lotController, gateController, isAdmin);
                break;
            case 5:
                // Delegates role-specific options (My Fines / Search / Record / Edit Penalty)
                enforcement_view::runEnforcementMenu(enforcementController, *currentUser);
                break;
            case 6:
                // Clear active session and return to the logged-out menu
                authController.logout(*currentUser);
                currentUser = nullptr;
                console::line("Logged out.");
                break;
            default:
                // Not reachable while promptInt limits the range to 0-6; kept as a safety net
                console::line("Invalid option. Please try again.");
                break;
        }
    }
}
