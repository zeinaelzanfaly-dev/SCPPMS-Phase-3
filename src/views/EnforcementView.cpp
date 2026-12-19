#include "views/EnforcementView.h"
#include "views/ConsoleView.h"
#include <iomanip>
#include <sstream>
#include <string>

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
            console::line("Invalid date and time. Use YYY-MM-DD HH:MM, for example 2026-12-17 10:30.");
        }
        return "";
    }

    // Prompts for a date or blank filter; returns "invalid after 3 failed tries.
    static std::string askDateOrBlank(const std::string& label) {
        for (int attempt=0; attempt<3; ++attempt) {
            std::string answer = console::prompt(label);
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
            int choice = console::promptInt("Choose a type (1-4)", 1, 4);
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

} //namespace enforcement_view

