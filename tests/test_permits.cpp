#include "doctest.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "controllers/PermitController.h"
#include "models/Enums.h"
#include "models/GuestPass.h"
#include "models/ParkingAdministrator.h"
#include "models/ParkingPermit.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "repositories/InMemoryRepository.h"
#include "util/Csv.h"
#include "util/Date.h"
#include "util/Text.h"
#include "views/PermitView.h"

namespace {

// ---------------------------------------------------------------------------
// The ONLY places that depend on how Member A builds User and Vehicle.
// If A's constructors look different, change just these three helpers.
// Assumed: User(userId, name, email, passwordHash)
//          Vehicle(plate, vehicleType, ownerId, color, model)
// ---------------------------------------------------------------------------
class TestStudent : public User {
public:
    TestStudent(int userId, const std::string& name, const std::string& email,
                const std::string& passwordHash)
        : User(userId, name, email, passwordHash) {}
    UserRole getRole() const override { return UserRole::Student; }
    std::string extraFields() const override { return ""; }
};

TestStudent makeStudent(int userId) {
    return TestStudent(userId, "Test Student", "student@uni.edu", "hash");
}

ParkingAdministrator makeAdmin() {
    return ParkingAdministrator(100, "Test Admin", "admin@uni.edu", "hash");
}

Vehicle makeVehicle(const std::string& plate, int ownerId) {
    return Vehicle(plate, "Car", ownerId, "Blue", "Corolla");
}

// In-memory repositories plus the controller that uses them.
struct Fixture {
    InMemoryRepository<ParkingPermit> permits;
    InMemoryRepository<Vehicle> vehicles;
    PermitController controller;
    Fixture() : controller(permits, vehicles) {}
};

// Pretends to be the keyboard and screen. Restores the real ones when it goes
// out of scope. Read output() and destroy it BEFORE using CHECK, because
// doctest prints failures to the screen too.
struct FakeConsole {
    std::istringstream in;
    std::ostringstream out;
    std::streambuf* oldIn;
    std::streambuf* oldOut;
    explicit FakeConsole(const std::string& typed)
        : in(typed), oldIn(std::cin.rdbuf(in.rdbuf())), oldOut(std::cout.rdbuf(out.rdbuf())) {}
    ~FakeConsole() {
        std::cin.rdbuf(oldIn);
        std::cout.rdbuf(oldOut);
    }
    std::string output() const { return out.str(); }
};

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

ParkingPermit makePermit(int id, PermitStatus status, const std::string& lotId = "") {
    return ParkingPermit(id, "ABC123", 1, "Semester", "2025-01-10", "2025-05-10",
                         lotId, status, "");
}

}  // namespace

// ------------------------------------------------------------------------ AT-03

TEST_CASE("AT-03: apply for a permit") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    fx.vehicles.add(makeVehicle("ABC123", 1));
    fx.vehicles.add(makeVehicle("OTHER9", 2));

    SUBCASE("a valid application is stored as pending review") {
        CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") ==
              SubmitResult::Success);
        std::vector<ParkingPermit> mine = fx.controller.getPermitsOf(1);
        REQUIRE(mine.size() == 1);
        CHECK(mine[0].getPermitId() == 1);
        CHECK(mine[0].getStatus() == PermitStatus::PendingReview);
        CHECK(mine[0].getPlateNumber() == "ABC123");
        CHECK(mine[0].getOwnerId() == 1);
        CHECK(mine[0].getPermitType() == "Semester");
        CHECK(mine[0].getIssueDate() == todayString());
        CHECK(mine[0].getExpiryDate() == addMonths(todayString(), 4));
    }

    SUBCASE("an academic year permit lasts longer") {
        CHECK(fx.controller.submitApplication(student, "ABC123", "AcademicYear") ==
              SubmitResult::Success);
        CHECK(fx.controller.getPermitsOf(1)[0].getExpiryDate() ==
              addMonths(todayString(), 10));
    }

    SUBCASE("permit numbers go up by one") {
        fx.vehicles.add(makeVehicle("SECOND1", 1));
        CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);
        CHECK(fx.controller.submitApplication(student, "SECOND1", "Semester") == SubmitResult::Success);
        std::vector<ParkingPermit> mine = fx.controller.getPermitsOf(1);
        REQUIRE(mine.size() == 2);
        CHECK(mine[0].getPermitId() == 1);
        CHECK(mine[1].getPermitId() == 2);
    }

    SUBCASE("empty plate or empty type is refused") {
        CHECK(fx.controller.submitApplication(student, "", "Semester") == SubmitResult::MissingFields);
        CHECK(fx.controller.submitApplication(student, "   ", "Semester") == SubmitResult::MissingFields);
        CHECK(fx.controller.submitApplication(student, "ABC123", "") == SubmitResult::MissingFields);
        CHECK(fx.permits.getAll().empty());
    }

    SUBCASE("a wrong permit type is refused") {
        CHECK(fx.controller.submitApplication(student, "ABC123", "Gold") == SubmitResult::InvalidType);
        CHECK(fx.controller.submitApplication(student, "ABC123", "semester") == SubmitResult::InvalidType);
        CHECK(fx.controller.submitApplication(student, "ABC123", "Guest") == SubmitResult::InvalidType);
        CHECK(fx.permits.getAll().empty());
    }

    SUBCASE("an unknown plate is refused") {
        CHECK(fx.controller.submitApplication(student, "ZZZ999", "Semester") == SubmitResult::UnknownVehicle);
        CHECK(fx.controller.submitApplication(student, "AB,C\n1", "Semester") == SubmitResult::UnknownVehicle);
        CHECK(fx.permits.getAll().empty());
    }

    SUBCASE("a vehicle of another user is refused") {
        CHECK(fx.controller.submitApplication(student, "OTHER9", "Semester") == SubmitResult::NotOwner);
        CHECK(fx.permits.getAll().empty());
    }

    SUBCASE("a second application while one is pending is refused") {
        CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);
        CHECK(fx.controller.submitApplication(student, "ABC123", "AcademicYear") == SubmitResult::DuplicatePermit);
        CHECK(fx.permits.getAll().size() == 1);
    }

    SUBCASE("a second application while the permit is active is refused") {
        fx.permits.add(ParkingPermit(1, "ABC123", 1, "Semester", "2025-01-10",
                                     addMonths(todayString(), 2), "",
                                     PermitStatus::Active, ""));
        CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::DuplicatePermit);
    }

    SUBCASE("applying again is fine after a rejection or an expiry") {
        fx.permits.add(makePermit(1, PermitStatus::Rejected));
        CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);
        fx.permits.add(ParkingPermit(5, "SECOND1", 1, "Semester", "2025-01-10", "2025-05-10", "",
                                     PermitStatus::Active, ""));  // active but its date has passed
        fx.vehicles.add(makeVehicle("SECOND1", 1));
        CHECK(fx.controller.submitApplication(student, "SECOND1", "Semester") == SubmitResult::Success);
    }
}

// ------------------------------------------------------------------------ AT-04

TEST_CASE("AT-04: administrator reviews permit applications") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    ParkingAdministrator admin = makeAdmin();
    fx.vehicles.add(makeVehicle("ABC123", 1));
    REQUIRE(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);

    SUBCASE("the new application is in the pending list") {
        std::vector<ParkingPermit> pending = fx.controller.listPending();
        REQUIRE(pending.size() == 1);
        CHECK(pending[0].getPlateNumber() == "ABC123");
    }

    SUBCASE("approving makes the permit active and removes it from the list") {
        CHECK(fx.controller.review(admin, 1, true, "") == ReviewResult::Success);
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::Active);
        CHECK(fx.controller.listPending().empty());
    }

    SUBCASE("rejecting with a reason stores the reason") {
        CHECK(fx.controller.review(admin, 1, false, "Photo is blurry") == ReviewResult::Success);
        ParkingPermit permit = fx.controller.getPermitsOf(1)[0];
        CHECK(permit.getStatus() == PermitStatus::Rejected);
        CHECK(permit.getRejectReason() == "Photo is blurry");
    }

    SUBCASE("rejecting without a reason is refused and nothing changes") {
        CHECK(fx.controller.review(admin, 1, false, "") == ReviewResult::MissingReason);
        CHECK(fx.controller.review(admin, 1, false, "   ") == ReviewResult::MissingReason);
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::PendingReview);
    }

    SUBCASE("a reason with commas and line breaks is cleaned") {
        CHECK(fx.controller.review(admin, 1, false, "blurry, unreadable\nplease resend") == ReviewResult::Success);
        CHECK(isCsvSafe(fx.controller.getPermitsOf(1)[0].getRejectReason()));
        CHECK(splitCsvLine(fx.controller.getPermitsOf(1)[0].toCsv()).size() == 9);
    }

    SUBCASE("only an administrator may review") {
        CHECK(fx.controller.review(student, 1, true, "") == ReviewResult::NotAuthorized);
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::PendingReview);
    }

    SUBCASE("unknown permit numbers are refused") {
        CHECK(fx.controller.review(admin, 0, true, "") == ReviewResult::UnknownPermit);
        CHECK(fx.controller.review(admin, -5, true, "") == ReviewResult::UnknownPermit);
        CHECK(fx.controller.review(admin, 999, true, "") == ReviewResult::UnknownPermit);
    }

    SUBCASE("a permit cannot be reviewed twice") {
        CHECK(fx.controller.review(admin, 1, true, "") == ReviewResult::Success);
        CHECK(fx.controller.review(admin, 1, true, "") == ReviewResult::NotPending);
        CHECK(fx.controller.review(admin, 1, false, "too late") == ReviewResult::NotPending);
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::Active);
    }

    SUBCASE("lists with no result are empty, not errors") {
        CHECK(fx.controller.getPermitsOf(999).empty());
        CHECK(fx.controller.getPermitsOf(-1).empty());
        fx.controller.review(admin, 1, true, "");
        CHECK(fx.controller.listPending().empty());
    }
}

// ---------------------------------------------------------- permit state rules

TEST_CASE("ParkingPermit: status rules") {
    ParkingPermit permit = makePermit(1, PermitStatus::PendingReview);

    SUBCASE("a pending permit cannot be used or changed in the wrong way") {
        CHECK_FALSE(permit.isValid("L1", "2025-03-01"));
        CHECK_FALSE(permit.suspend());
        CHECK_FALSE(permit.reinstate());
        CHECK_FALSE(permit.markExpired());
    }

    SUBCASE("approve, suspend, reinstate, expire") {
        CHECK(permit.approve());
        CHECK_FALSE(permit.approve());
        CHECK(permit.isValid("L1", "2025-03-01"));
        CHECK(permit.suspend());
        CHECK_FALSE(permit.isValid("L1", "2025-03-01"));
        CHECK_FALSE(permit.suspend());
        CHECK(permit.reinstate());
        CHECK(permit.markExpired());
        CHECK_FALSE(permit.markExpired());
        CHECK_FALSE(permit.reinstate());
        CHECK_FALSE(permit.approve());
    }

    SUBCASE("reject needs a reason and only works on pending permits") {
        CHECK_FALSE(permit.reject(""));
        CHECK_FALSE(permit.reject("   "));
        CHECK(permit.getStatus() == PermitStatus::PendingReview);
        CHECK(permit.reject("Bad, docs\n"));
        CHECK(isCsvSafe(permit.getRejectReason()));
        CHECK_FALSE(permit.approve());
        CHECK_FALSE(permit.reject("again"));
    }

    SUBCASE("the expiry day is still valid, the next day is not") {
        permit.approve();
        CHECK(permit.isValid("L1", "2025-05-10"));
        CHECK_FALSE(permit.isValid("L1", "2025-05-11"));
        CHECK_FALSE(permit.isExpired("2025-05-10"));
        CHECK(permit.isExpired("2025-05-11"));
        CHECK(permit.isExpired("not a date"));  // cannot prove it is valid
    }

    SUBCASE("a permit for one lot is not valid in another") {
        ParkingPermit lotA = makePermit(2, PermitStatus::Active, "A");
        CHECK(lotA.isValid("A", "2025-02-01"));
        CHECK_FALSE(lotA.isValid("B", "2025-02-01"));
    }
}

TEST_CASE("ParkingPermit: renew") {
    ParkingPermit running = makePermit(1, PermitStatus::Active);

    CHECK_FALSE(running.renew("Semester", "2025-03-01"));     // still running
    CHECK_FALSE(running.renew("Gold", "2026-01-01"));         // bad type
    CHECK_FALSE(running.renew("Semester", "bad date"));       // bad date
    CHECK(running.renew("AcademicYear", "2026-01-01"));
    CHECK(running.getExpiryDate() == "2026-11-01");
    CHECK(running.getIssueDate() == "2026-01-01");
    CHECK(running.getPermitType() == "AcademicYear");
    CHECK(running.getStatus() == PermitStatus::PendingReview);
    CHECK_FALSE(running.renew("Semester", "2027-01-01"));     // pending cannot renew

    ParkingPermit rejected = makePermit(2, PermitStatus::Rejected);
    CHECK_FALSE(rejected.renew("Semester", "2026-01-01"));
}

TEST_CASE("ParkingPermit: csv round trip and damaged lines") {
    ParkingPermit permit = makePermit(7, PermitStatus::Active, "A");
    std::string line = permit.toCsv();
    CHECK(splitCsvLine(line).size() == 9);
    CHECK(ParkingPermit::fromCsv(line).toCsv() == line);

    ParkingPermit rejected = makePermit(8, PermitStatus::PendingReview);
    rejected.reject("No documents");
    ParkingPermit back = ParkingPermit::fromCsv(rejected.toCsv());
    CHECK(back.getStatus() == PermitStatus::Rejected);
    CHECK(back.getRejectReason() == "No documents");

    // every damaged line gives an item with an empty id and never throws
    const std::vector<std::string> damaged = {
        "",
        "1,2,3",
        "x,AB,1,Semester,2025-01-10,2025-05-10,,Active,",
        "0,AB,1,Semester,2025-01-10,2025-05-10,,Active,",
        "-3,AB,1,Semester,2025-01-10,2025-05-10,,Active,",
        "1,AB,-4,Semester,2025-01-10,2025-05-10,,Active,",
        "1,,1,Semester,2025-01-10,2025-05-10,,Active,",
        "1,AB,1,Semester,2025-13-10,2025-05-10,,Active,",
        "1,AB,1,Semester,2025-06-10,2025-05-10,,Active,",
        "1,AB,1,Semester,2025-01-10,2025-05-10,,Flying,",
        "1,AB,1,Semester,2025-01-10,2025-05-10,,Active,,extra"};
    for (const std::string& bad : damaged) {
        CHECK(ParkingPermit::fromCsv(bad).getId().empty());
    }
}

TEST_CASE("ParkingPermit: text with commas or line breaks is cleaned") {
    ParkingPermit dirty(3, "AB,C\n1", 5, "Semester", "2025-01-10", "2025-05-10",
                        "L,1", PermitStatus::Active, "");
    CHECK(dirty.getPlateNumber() == "AB C 1");
    CHECK(splitCsvLine(dirty.toCsv()).size() == 9);
}

TEST_CASE("ParkingPermit: permit types") {
    CHECK(ParkingPermit::isValidPermitType("Semester"));
    CHECK(ParkingPermit::isValidPermitType("AcademicYear"));
    CHECK_FALSE(ParkingPermit::isValidPermitType("semester"));
    CHECK_FALSE(ParkingPermit::isValidPermitType(""));
    CHECK(ParkingPermit::monthsForType("Semester") == 4);
    CHECK(ParkingPermit::monthsForType("AcademicYear") == 10);
    CHECK(ParkingPermit::monthsForType("Guest") == 0);
}

// ------------------------------------------------------- guest pass, admin role

TEST_CASE("GuestPass: works wherever a ParkingPermit is expected") {
    GuestPass pass(3, "GUEST1", 7, GuestPass::PERMIT_TYPE, "2025-02-01", "2025-02-01",
                   "", PermitStatus::PendingReview, "", "Sam, Visitor", 0);
    CHECK(pass.getVisitorName() == "Sam  Visitor");

    CHECK_FALSE(pass.issue(0));
    CHECK_FALSE(pass.issue(-1));
    CHECK(pass.getStatus() == PermitStatus::PendingReview);
    CHECK(pass.issue(7));
    CHECK(pass.getStatus() == PermitStatus::Active);
    CHECK(pass.getHostId() == 7);
    CHECK_FALSE(pass.issue(7));
    CHECK_FALSE(pass.renew("Semester", "2026-01-01"));

    const ParkingPermit& asPermit = pass;
    CHECK(asPermit.isValid("X", "2025-02-01"));
    CHECK_FALSE(asPermit.isValid("X", "2025-02-02"));
    CHECK(asPermit.toCsv() == pass.toCsv());
}

TEST_CASE("GuestPass: csv round trip and damaged lines") {
    GuestPass pass(3, "GUEST1", 7, "Guest", "2025-02-01", "2025-02-01", "",
                   PermitStatus::Active, "", "Sam", 7);
    CHECK(splitCsvLine(pass.toCsv()).size() == 11);
    GuestPass back = GuestPass::fromCsv(pass.toCsv());
    CHECK(back.toCsv() == pass.toCsv());
    CHECK(back.getHostId() == 7);

    CHECK(GuestPass::fromCsv("").getId().empty());
    CHECK(GuestPass::fromCsv(makePermit(1, PermitStatus::Active).toCsv()).getId().empty());
    CHECK(GuestPass::fromCsv("3,G,7,Guest,2025-02-01,2025-02-01,,Active,, ,7").getId().empty());
    CHECK(GuestPass::fromCsv("3,G,7,Guest,2025-02-01,2025-02-01,,Active,,Sam,x").getId().empty());
    CHECK(GuestPass::fromCsv("3,G,7,Guest,2025-02-01,2025-02-01,,Active,,Sam,-2").getId().empty());
    CHECK_FALSE(GuestPass::fromCsv("3,G,7,Guest,2025-02-01,2025-02-01,,PendingReview,,Sam,0").getId().empty());
}

TEST_CASE("ParkingAdministrator: works wherever a User is expected") {
    ParkingAdministrator admin = makeAdmin();
    const User& user = admin;
    CHECK(user.getRole() == UserRole::Administrator);
    CHECK(user.canReviewPermits());
    CHECK(user.canRecordViolations());

    TestStudent student = makeStudent(1);
    const User& plainUser = student;
    CHECK_FALSE(plainUser.canReviewPermits());
}

// ------------------------------------------------------------------ the screens

TEST_CASE("PermitView: apply screen") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    fx.vehicles.add(makeVehicle("ABC123", 1));
    std::string printed;

    SUBCASE("a good answer submits the application") {
        {
            FakeConsole console("ABC123\n1\n");
            permit_view::applyForPermitScreen(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "Application submitted successfully"));
        REQUIRE(fx.controller.getPermitsOf(1).size() == 1);
        CHECK(fx.controller.getPermitsOf(1)[0].getPermitType() == "Semester");
    }

    SUBCASE("bad answers are asked again") {
        {
            FakeConsole console("\n   \nABC123\nx\n9\n2\n");
            permit_view::applyForPermitScreen(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "This cannot be empty"));
        CHECK(contains(printed, "Please enter a number from 0 to 2"));
        CHECK(contains(printed, "Application submitted successfully"));
        REQUIRE(fx.controller.getPermitsOf(1).size() == 1);
        CHECK(fx.controller.getPermitsOf(1)[0].getPermitType() == "AcademicYear");
    }

    SUBCASE("an unknown plate shows a message") {
        {
            FakeConsole console("NOPE\n1\n");
            permit_view::applyForPermitScreen(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "Register the vehicle first"));
        CHECK(fx.permits.getAll().empty());
    }

    SUBCASE("typing back or ending the input leaves quietly") {
        {
            FakeConsole console("back\n");
            permit_view::applyForPermitScreen(fx.controller, student);
        }
        {
            FakeConsole console("");
            permit_view::applyForPermitScreen(fx.controller, student);
        }
        CHECK(fx.permits.getAll().empty());
    }
}

TEST_CASE("PermitView: review screen") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    ParkingAdministrator admin = makeAdmin();
    fx.vehicles.add(makeVehicle("ABC123", 1));
    REQUIRE(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);
    std::string printed;

    SUBCASE("approve") {
        {
            FakeConsole console("1\n1\n");
            permit_view::reviewPermitsScreen(fx.controller, admin);
            printed = console.output();
        }
        CHECK(contains(printed, "Permit approved."));
        CHECK(contains(printed, "No permits are waiting for review."));
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::Active);
    }

    SUBCASE("reject asks again until there is a reason") {
        {
            FakeConsole console("1\n2\n\nToo blurry\n");
            permit_view::reviewPermitsScreen(fx.controller, admin);
            printed = console.output();
        }
        CHECK(contains(printed, "This cannot be empty"));
        CHECK(contains(printed, "Permit rejected."));
        CHECK(fx.controller.getPermitsOf(1)[0].getRejectReason() == "Too blurry");
    }

    SUBCASE("an unknown permit number shows a message and the screen goes on") {
        {
            FakeConsole console("55\n1\n0\n");
            permit_view::reviewPermitsScreen(fx.controller, admin);
            printed = console.output();
        }
        CHECK(contains(printed, "No permit has that number."));
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::PendingReview);
    }

    SUBCASE("a student cannot use it") {
        {
            FakeConsole console("1\n1\n");
            permit_view::reviewPermitsScreen(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "Only an administrator can review permits."));
        CHECK(fx.controller.getPermitsOf(1)[0].getStatus() == PermitStatus::PendingReview);
    }
}

TEST_CASE("PermitView: my permits and the menu") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    ParkingAdministrator admin = makeAdmin();
    fx.vehicles.add(makeVehicle("ABC123", 1));
    std::string printed;

    SUBCASE("no permits gives a friendly message") {
        {
            FakeConsole console("");
            permit_view::listMyPermitsScreen(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "You have no permits."));
    }

    SUBCASE("a student's menu has no review entry and re-asks bad choices") {
        {
            FakeConsole console("3\nabc\n\n2\n0\n");
            permit_view::runPermitMenu(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "Please enter a number from 0 to 2"));
        CHECK(contains(printed, "You have no permits."));
        CHECK_FALSE(contains(printed, "Review pending permits"));
    }

    SUBCASE("an administrator's menu has the review entry") {
        {
            FakeConsole console("3\n0\n");
            permit_view::runPermitMenu(fx.controller, admin);
            printed = console.output();
        }
        CHECK(contains(printed, "Review pending permits"));
        CHECK(contains(printed, "No permits are waiting for review."));
    }

    SUBCASE("applying through the menu shows up in my permits") {
        {
            FakeConsole console("1\nABC123\n1\n2\n0\n");
            permit_view::runPermitMenu(fx.controller, student);
            printed = console.output();
        }
        CHECK(contains(printed, "Application submitted successfully"));
        CHECK(contains(printed, "PendingReview"));
    }

    SUBCASE("the menu ends quietly when the input ends") {
        {
            FakeConsole console("");
            permit_view::runPermitMenu(fx.controller, student);
        }
        CHECK(fx.permits.getAll().empty());
    }
}

// --- Fix: plate case must not matter ---
TEST_CASE("Permit application accepts a plate typed in another case") {
    Fixture fx;
    TestStudent student = makeStudent(1);
    fx.vehicles.add(makeVehicle("abc123", 1));
    CHECK(fx.controller.submitApplication(student, "ABC123", "Semester") == SubmitResult::Success);
    // stored exactly as the vehicle was registered
    CHECK(fx.controller.getPermitsOf(1)[0].getPlateNumber() == "abc123");
    // a second application with another spelling is a duplicate
    CHECK(fx.controller.submitApplication(student, "Abc123", "Semester") == SubmitResult::DuplicatePermit);
}
