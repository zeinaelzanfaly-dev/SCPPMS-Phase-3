#include "views/PermitView.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "models/Enums.h"
#include "util/Csv.h"
#include "util/Text.h"

namespace {

// Prints a question and reads one line. false = the input has ended.
bool readAnswer(const std::string& label, std::string& answer) {
    std::cout << label << std::flush;
    if (!std::getline(std::cin, answer)) {
        return false;
    }
    answer = trim(answer);
    return true;
}

std::string toLowerText(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// Asks until the answer is a whole number from low to high.
// false = the input has ended.
bool askNumber(const std::string& label, int low, int high, int& result) {
    while (true) {
        std::string answer;
        if (!readAnswer(label, answer)) {
            return false;
        }
        int value = 0;
        if (tryParseInt(answer, value) && value >= low && value <= high) {
            result = value;
            return true;
        }
        std::cout << "Please enter a number from " << low << " to " << high << ".\n";
    }
}

// Asks until the answer is not empty. false = the user typed 'back' or the
// input has ended.
bool askText(const std::string& label, std::string& result) {
    while (true) {
        std::string answer;
        if (!readAnswer(label, answer)) {
            return false;
        }
        if (toLowerText(answer) == "back") {
            return false;
        }
        if (answer.empty()) {
            std::cout << "This cannot be empty. Type 'back' to cancel.\n";
            continue;
        }
        result = answer;
        return true;
    }
}

std::string messageFor(SubmitResult result) {
    switch (result) {
        case SubmitResult::Success:
            return "Application submitted successfully";
        case SubmitResult::MissingFields:
            return "Please fill in every field.";
        case SubmitResult::InvalidType:
            return "Permit type must be Semester or AcademicYear.";
        case SubmitResult::UnknownVehicle:
            return "No registered vehicle has that plate. Register the vehicle first.";
        case SubmitResult::NotOwner:
            return "That vehicle is registered to another user.";
        case SubmitResult::DuplicatePermit:
            return "This vehicle already has a permit that is pending or active.";
        case SubmitResult::InvalidDate:
            return "The permit dates could not be worked out. Please try again.";
        case SubmitResult::NoFreeId:
            return "No permit number is free. Please contact an administrator.";
    }
    return "Something went wrong. Please try again.";
}

std::string messageFor(ReviewResult result) {
    switch (result) {
        case ReviewResult::Success:
            return "Done.";
        case ReviewResult::NotAuthorized:
            return "Only an administrator can review permits.";
        case ReviewResult::UnknownPermit:
            return "No permit has that number.";
        case ReviewResult::NotPending:
            return "That permit has already been reviewed.";
        case ReviewResult::MissingReason:
            return "Please give a reason for rejecting.";
    }
    return "Something went wrong. Please try again.";
}

void printPermitTable(const std::vector<ParkingPermit>& permits, bool showOwner) {
    std::cout << std::left << std::setw(6) << "No." << std::setw(12) << "Plate";
    if (showOwner) {
        std::cout << std::setw(8) << "Owner";
    }
    std::cout << std::setw(14) << "Type" << std::setw(15) << "Status"
              << std::setw(12) << "Issued" << std::setw(12) << "Expires"
              << "Lot\n";
    for (const ParkingPermit& permit : permits) {
        std::cout << std::left << std::setw(6) << permit.getPermitId()
                  << std::setw(12) << permit.getPlateNumber();
        if (showOwner) {
            std::cout << std::setw(8) << permit.getOwnerId();
        }
        std::cout << std::setw(14) << permit.getPermitType() << std::setw(15)
                  << enumName(permit.getStatus()) << std::setw(12)
                  << permit.getIssueDate() << std::setw(12) << permit.getExpiryDate()
                  << (permit.getLotId().empty() ? "any" : permit.getLotId()) << "\n";
        if (permit.getStatus() == PermitStatus::Rejected &&
            !permit.getRejectReason().empty()) {
            std::cout << "      Reason: " << permit.getRejectReason() << "\n";
        }
    }
}

}  // namespace

namespace permit_view {

void applyForPermitScreen(PermitController& controller, const User& applicant) {
    std::cout << "\n=== Apply for a parking permit ===\n";

    std::string plate;
    if (!askText("Licence plate (or 'back'): ", plate)) {
        return;
    }
    std::cout << "Permit type:\n  1. Semester\n  2. Academic year\n";
    int choice = 0;
    if (!askNumber("Choose 1 or 2 (0 to go back): ", 0, 2, choice) || choice == 0) {
        return;
    }
    std::string type =
        (choice == 1) ? ParkingPermit::TYPE_SEMESTER : ParkingPermit::TYPE_ACADEMIC_YEAR;

    std::cout << messageFor(controller.submitApplication(applicant, plate, type))
              << "\n";
}

void reviewPermitsScreen(PermitController& controller, const User& admin) {
    std::cout << "\n=== Review permit applications ===\n";
    if (!admin.canReviewPermits()) {
        std::cout << messageFor(ReviewResult::NotAuthorized) << "\n";
        return;
    }

    while (true) {
        std::vector<ParkingPermit> pending = controller.listPending();
        if (pending.empty()) {
            std::cout << "No permits are waiting for review.\n";
            return;
        }
        printPermitTable(pending, true);

        int permitId = 0;
        if (!askNumber("Permit number to review (0 to go back): ", 0,
                       std::numeric_limits<int>::max(), permitId) ||
            permitId == 0) {
            return;
        }
        std::cout << "  1. Approve\n  2. Reject\n";
        int action = 0;
        if (!askNumber("Choose 1 or 2 (0 to cancel): ", 0, 2, action) || action == 0) {
            continue;
        }

        ReviewResult result;
        if (action == 1) {
            result = controller.review(admin, permitId, true, "");
        } else {
            std::string reason;
            if (!askText("Reason for rejecting (or 'back'): ", reason)) {
                continue;
            }
            result = controller.review(admin, permitId, false, reason);
        }
        if (result == ReviewResult::Success) {
            std::cout << (action == 1 ? "Permit approved." : "Permit rejected.") << "\n";
        } else {
            std::cout << messageFor(result) << "\n";
        }
    }
}

void listMyPermitsScreen(const PermitController& controller, const User& user) {
    std::cout << "\n=== My permits ===\n";
    std::vector<ParkingPermit> mine = controller.getPermitsOf(user.getUserId());
    if (mine.empty()) {
        std::cout << "You have no permits.\n";
        return;
    }
    printPermitTable(mine, false);
}

void runPermitMenu(PermitController& controller, const User& currentUser) {
    while (true) {
        std::cout << "\n=== Parking permits ===\n"
                  << "  1. Apply for a permit\n"
                  << "  2. My permits\n";
        bool canReview = currentUser.canReviewPermits();
        if (canReview) {
            std::cout << "  3. Review pending permits\n";
        }
        std::cout << "  0. Back\n";

        int choice = 0;
        if (!askNumber("Choose: ", 0, canReview ? 3 : 2, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            applyForPermitScreen(controller, currentUser);
        } else if (choice == 2) {
            listMyPermitsScreen(controller, currentUser);
        } else {
            reviewPermitsScreen(controller, currentUser);
        }
    }
}

}  // namespace permit_view
