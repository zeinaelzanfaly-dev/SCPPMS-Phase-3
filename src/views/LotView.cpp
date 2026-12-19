#include "views/LotView.h"

#include <cctype>
#include <string>
#include <vector>

#include "models/ParkingLot.h"
#include "views/ConsoleView.h"

namespace {

bool isValidDateString(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) {
            return false;
        }
    }
    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1900 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    const bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = 31;
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        maxDay = 30;
    } else if (month == 2) {
        maxDay = isLeap ? 29 : 28;
    }
    return day <= maxDay;
}

std::string promptDate(const std::string& label) {
    while (true) {
        const std::string value = console::promptOptional(label);
        if (value.empty()) {
            return "";
        }
        if (isValidDateString(value)) {
            return value;
        }
        console::line("Invalid date format. Please use YYYY-MM-DD.");
    }
}

void applyEventScreen(LotController& lotController) {
    console::header("Record Vehicle Entry / Exit");
    lot_view::showAvailabilityScreen(lotController);
    const std::string lotId = console::prompt("Lot ID");
    if (lotId.empty()) {
        return;
    }
    console::line("1. Vehicle Entered (-1)");
    console::line("2. Vehicle Left (+1)");
    const int action = console::promptInt("Choose action", 1, 2);
    const int delta = (action == 1) ? -1 : 1;

    if (lotController.applyEvent(lotId, delta)) {
        console::line("Lot availability updated successfully.");
    } else {
        console::line("Could not update lot (unknown lot, closed, or count out of bounds).");
    }
}

void closeReopenScreen(LotController& lotController) {
    console::header("Close / Reopen Parking Lot");
    lot_view::showAvailabilityScreen(lotController);
    const std::string lotId = console::prompt("Lot ID");
    if (lotId.empty()) {
        return;
    }
    console::line("1. Close Lot");
    console::line("2. Reopen Lot");
    const int action = console::promptInt("Choose action", 1, 2);

    const bool ok = (action == 1) ? lotController.closeLot(lotId)
                                  : lotController.reopenLot(lotId);
    if (ok) {
        console::line(action == 1 ? "Lot closed successfully."
                                  : "Lot reopened successfully.");
    } else {
        console::line("Operation not allowed (unknown lot or lot is already in that state).");
    }
}

}  // namespace

namespace lot_view {

void showAvailabilityScreen(LotController& lotController) {
    console::header("Live Parking Availability");
    const std::vector<ParkingLot> lots = lotController.getAllLots();
    if (lots.empty()) {
        console::line("No parking lots found.");
        return;
    }

    for (const auto& lot : lots) {
        const std::string row = lot.getLotId() + " | " + lot.getName() +
                                " | Zone: " + lot.getZoneType() +
                                " | Capacity: " + std::to_string(lot.getCapacity()) +
                                " | Available: " + lotController.availabilityText(lot);
        console::line(row);
    }
}

void gateCheckScreen(GateController& gateController) {
    console::header("Electronic Gate Access Check");
    const std::string plate = console::prompt("License plate");
    if (plate.empty()) {
        return;
    }
    const std::string lotId = console::prompt("Lot ID (e.g., LotA)");
    if (lotId.empty()) {
        return;
    }
    const std::string today = promptDate("Today's date (YYYY-MM-DD)");
    if (today.empty()) {
        return;
    }

    const AccessDecision decision = gateController.requestEntry(plate, lotId, today);
    if (decision.approved) {
        console::line("APPROVED: Gate barrier opening.");
    } else {
        console::line("DENIED: " + decision.reason);
    }
}

void correctCountScreen(LotController& lotController) {
    console::header("Correct Lot Available Count");
    showAvailabilityScreen(lotController);

    const std::vector<ParkingLot> lots = lotController.getAllLots();
    if (lots.empty()) {
        return;
    }

    const std::string lotId = console::prompt("Lot ID to correct");
    if (lotId.empty()) {
        return;
    }

    int maxCapacity = 10000;
    bool found = false;
    for (const auto& lot : lots) {
        if (lot.getLotId() == lotId) {
            maxCapacity = lot.getCapacity();
            found = true;
            break;
        }
    }
    if (!found) {
        console::line("Unknown lot ID.");
        return;
    }

    const int newCount = console::promptInt("New available count", 0, maxCapacity);
    if (lotController.correctCount(lotId, newCount)) {
        console::line("Lot count corrected successfully.");
    } else {
        console::line("Failed to correct lot count.");
    }
}

void runLotMenu(LotController& lotController,
                GateController& gateController,
                bool isAdmin) {
    while (true) {
        console::header("Lots & Gate Menu");
        console::line("1. View Live Parking Availability");
        console::line("2. Electronic Gate Access Check");
        if (isAdmin) {
            console::line("3. Record Vehicle Entry / Exit Event");
            console::line("4. Correct Lot Available Count");
            console::line("5. Close / Reopen Parking Lot");
        }
        console::line("0. Back to Main Menu");

        const int maxChoice = isAdmin ? 5 : 2;
        const int choice = console::promptInt("Select option", 0, maxChoice);
        if (choice == 0) {
            return;
        }

        switch (choice) {
            case 1:
                showAvailabilityScreen(lotController);
                break;
            case 2:
                gateCheckScreen(gateController);
                break;
            case 3:
                if (isAdmin) {
                    applyEventScreen(lotController);
                }
                break;
            case 4:
                if (isAdmin) {
                    correctCountScreen(lotController);
                }
                break;
            case 5:
                if (isAdmin) {
                    closeReopenScreen(lotController);
                }
                break;
            default:
                break;
        }
    }
}

}  // namespace lot_view