#include "views/EnforcementView.h"
#include "views/ConsoleView.h"
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

// Helper functions marked static are private to this file.
namespace enforcement_view {

    // Formats a monetary amount with two decimal places.
    static std::string money(double amount) {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2) << amount;
        return out.str();
    }

    // Prompts for a date-time string up to 3 times; returns "" if cancelled.
    static std::string askDateTime(const std::string& label) {
        for(int attempt=0; attempt<3; ++attempt) {
            std::string answer = console::prompt(label);
            if (EnforcementController::isValidDateTime(answer)) {
                return answer;
            }
            console::line("Invalid date and time. Use YYYY-MM-DD HH:MM, for example 2026-12-17 10:30.");
        }
        return "";
    }

    // Prompts for a date or blank filter; returns "invalid after 3 failed tries.
    static std::string askDateOrBlank(const std::string& label) {
        for (int attempt=0; attempt<3; ++attempt) {
            std::string answer = console::promptOptional(label);
            if (answer.empty()) {
                return "";
            }
            if (EnforcementController::isValidDate(answer)) {
                return answer;
            }
            console::line("Invalid date. Use YYYY-MM-DD, or leave it empty.");
        }
        return "invalid";
    }

    // Shows a numbered menu and reads a ViolationType choice up to 3 times.
    static bool askViolationType(ViolationType& type) {
        console::line("1. Expired permit");
        console::line("2. No permit");
        console::line("3. Wrong lot");
        console::line("4. Overstay");

        for (int attempt=0; attempt<3; ++attempt) {
            int choice = console::promptInt("Choose a type", 1, 4);
            switch(choice) {
                case 1:
                    type = ViolationType::ExpiredPermit;
                    return true;
                case 2:
                    type = ViolationType::NoPermit;
                    return true;
                case 3:
                    type = ViolationType::WrongLot;
                    return true;
                case 4:
                    type = ViolationType::Overstay;
                    return true;
                default:
                    console::line("Please enter a number from 1 to 4");
                    break;  
            }
        }
        return false;
    }

    // Reads a decimal amount safely up to 3 times, rejecting trailing junk.
    static bool askAmount(double& amount) {
        for(int attempt=0; attempt<3; ++attempt) {
            std::string text = console::prompt("New amount");
            try {
                std::size_t used = 0;
                double value = std::stod(text, &used);
                if (used == text.size()) {
                    amount = value;
                    return true;
                }
            } catch (...) { 
            }
            console::line("Invalid amount. Enter a number such as 250 or 99.50.");
        }
        return false;
    }

    // Printing helpers for violations and fines.
    static void printViolation(const Violation& violation) {
        console::line(
        std::to_string(violation.getViolationId()) + " | "
        + violation.getPlateNumber()  + " | " + violation.getDateTime() +
        " | " + violation.getLocation() + " | " + enumName(violation.getType()));
    }

    static void printFine(const Fine& fine) {
        console::line(
        std::to_string(fine.getFineId()) + " | " +
        std::to_string(fine.getViolationId()) + " | " +
        money(fine.getAmount()) + " EGP | " +
        enumName(fine.getStatus()) + " | " +
        fine.getIssueDate());
    }


    //Screen 1: Officers record a violation and create a fine.
    // Officer screen: collects the input, asks the controller to record the violation,
    // then turns the result code into a message. No rules live here, only input/output.
    void recordViolationScreen(EnforcementController& controller, const User& user) {
        console::header("Record Violation");

        std::string plate = console::prompt("Plate number");
        ViolationType type;
        if (!askViolationType(type)) {
            return;
        }

        std::string location = console::prompt("Location");
        std::string dateTime = askDateTime("Date and time (YYYY-MM-DD HH:MM)");
        if (dateTime.empty()) {
            return;
        }

        Fine fine;
        RecordResult result = controller.recordViolation(user, plate, type, location, dateTime, fine);

        switch (result) {
            case RecordResult::Success:
                console::line("Violation recorded. Fine #" + std::to_string(fine.getFineId()) +
                          ": " + money(fine.getAmount()) + " EGP.");
                break;
            case RecordResult::NotAuthorised:
                console::line("You are not allowed to record violations.");
                break;
            case RecordResult::MissingFields:
                console::line("Plate and location are required.");
                break;
            case RecordResult::InvalidDateTime:
                console::line("Invalid date and time. Use YYYY-MM-DD HH:MM.");
                break;
            case RecordResult::UnknownVehicle:
                console::line("No registered vehicle has that plate. Check the plate or register the vehicle first.");
                break;
        }
}

    // Screen 2: Officers and admins search violations by plate and/or date range.
    void searchViolationsScreen(EnforcementController& controller, const User& user) {
        (void)user;
        console::header("Search Violations");

        std::string plate = console::promptOptional("Plate (blank = any)");
        std::string from = askDateOrBlank("From date (YYYY-MM-DD, blank = any)");
        std::string to = askDateOrBlank("To date (YYYY-MM-DD, blank = any)");

        std::vector<Violation> found = controller.search(plate, from, to);
        if (found.empty()) {
            console::line("No violations found. (Check that the dates are valid.)");
            return;
        }

        for (const Violation& v : found) {
            printViolation(v);
        }
    }

    // Screen 3: Administrators update a penalty amount in the table.
    void editPenaltyScreen(EnforcementController& controller, const User& user) {
        console::header("Edit Penalty");

        ViolationType type;
        if (!askViolationType(type)) {
            return;
        }

        double amount = 0.0;
        if (!askAmount(amount)) {
            return;
        }

        PenaltyResult result = controller.setPenalty(user, type, amount);
        switch (result) {
            case PenaltyResult::Success:
                console::line("Penalty updated.");
                break;
            case PenaltyResult::NotAuthorised:
                console::line("Only an administrator can change penalties.");
                break;
            case PenaltyResult::InvalidAmount:
                console::line("Invalid amount. Enter a number that is 0 or more.");
                break;
        }
    }

    // Screen 4: Students and faculty list their own fines.
    void listMyFinesScreen(const EnforcementController& controller, const User& user) {
        console::header("My Fines");

        std::vector<Fine> fines = controller.getFinesOf(user.getUserId());
        if (fines.empty()) {
            console::line("You have no fines.");
            return;
        }

        for (const Fine& f : fines) {
            printFine(f);
        }
    }

    // Screen 5: Role-based enforcement menu.
    // Shows a different menu for each role (officer, administrator, student/faculty)
    // and sends the choice to the matching screen. Loops until the user chooses 0.
    void runEnforcementMenu(EnforcementController& controller, const User& user) {
        while (true) {
            // The administrator is checked first: an administrator can also record violations,
            // so testing canRecordViolations() first would hide "Edit penalty" (AT-08).
            if (user.getRole() == UserRole::Administrator) {
                console::line("1. Record violation");
                console::line("2. Search violations");
                console::line("3. Edit penalty");
                console::line("0. Back");
                int choice = console::promptInt("Choose an option", 0, 3);
                switch (choice) {
                    case 0:
                        return;
                    case 1:
                        recordViolationScreen(controller, user);
                        break;
                    case 2:
                        searchViolationsScreen(controller, user);
                        break;
                    case 3:
                        editPenaltyScreen(controller, user);
                        break;
                }
            } else if (user.canRecordViolations()) {
                console::line("1. Record violation");
                console::line("2. Search violations");
                console::line("0. Back");
                int choice = console::promptInt("Choose an option", 0, 2);
                switch (choice) {
                    case 0:
                        return;
                    case 1:
                        recordViolationScreen(controller, user);
                        break;
                    case 2:
                        searchViolationsScreen(controller, user);
                        break;
                }
            } else {
                console::line("1. My fines");
                console::line("0. Back");
                int choice = console::promptInt("Choose an option", 0, 1);
                switch (choice) {
                    case 0:
                        return;
                    case 1:
                        listMyFinesScreen(controller, user);
                        break;
                }
            }
        }
    }
}  //namespace enforcement_view
