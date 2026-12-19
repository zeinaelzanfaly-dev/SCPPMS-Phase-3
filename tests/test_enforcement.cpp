#include "doctest.h"
#include "controllers/EnforcementController.h"
#include "models/Fine.h"
#include "models/PenaltyTable.h"
#include "models/SecurityOfficer.h"
#include "models/User.h"
#include "models/Vehicle.h"
#include "models/Violation.h"
#include "repositories/InMemoryRepository.h"
#include "views/ConsoleView.h"
#include "views/EnforcementView.h"
#include <iostream>
#include <sstream>


// A simple user for tests: any role, no extra CSV fields.
class TestUser : public User {
public:
    TestUser(int id, UserRole role)
        : User(id, "Test", "test@test", "hash"), role_(role) {}
    UserRole getRole() const override { return role_; }
    std::string extraFields() const override { return ""; }

private:
    UserRole role_;
};

// Gives every test a clean start: empty repositories, a controller, an officer, an admin,
// a student and one registered vehicle (plate 234abc, owner id 5).

struct EnforcementFixture {
    InMemoryRepository<Violation> violations;
    InMemoryRepository<Fine> fines;
    InMemoryRepository<Vehicle> vehicles;
    PenaltyTable penalties;
    EnforcementController controller;
    SecurityOfficer officer;
    TestUser admin;
    TestUser student;

    EnforcementFixture()
        : controller(violations, fines, vehicles, penalties),
          officer(1, "Officer", "officer@test", "hash", "B-100", "LotA"),
          admin(2, UserRole::Administrator),
          student(3, UserRole::Student) {
        vehicles.add(Vehicle("234abc", "sedan", 5, "red", "fiat"));
    }
};

// AT-07: a valid violation is saved and a fine is created with the penalty tab amount.
TEST_CASE_FIXTURE(EnforcementFixture, "AT-07: officer records a violation and a fine is created") {
    Fine fine;
    RecordResult result = controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                                                     "Lot A", "2026-12-17 10:30", fine);
    CHECK(result == RecordResult::Success);
    CHECK(violations.getAll().size() == 1);
    CHECK(fines.getAll().size() == 1);
    CHECK(fine.getOwnerId() == 5);
    CHECK(fine.getAmount() == doctest::Approx(200.0));
    CHECK(controller.search("234abc", "", "").size() == 1);
}

// AT-08: changing a penalty only affects fines created afterwards.
TEST_CASE_FIXTURE(EnforcementFixture, "AT-08: a new penalty amount applies only to new fines") {
    Fine first;
    controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                               "Lot A", "2026-12-17 10:30", first);
    CHECK(controller.setPenalty(admin, ViolationType::ExpiredPermit, 250.0) == PenaltyResult::Success);
    Fine second;
    controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                               "Lot A", "2026-12-17 11:00", second);
    CHECK(second.getAmount() == doctest::Approx(250.0));
    CHECK(fines.findById("1")->getAmount() == doctest::Approx(200.0));
}

// Input safety: an unknown plate is rejected and nothing is saved.
TEST_CASE_FIXTURE(EnforcementFixture, "3: unknown plate is rejected") {
    Fine fine;
    RecordResult result = controller.recordViolation(officer, "zzz999", ViolationType::NoPermit,
                                                     "Lot A", "2026-12-17 10:30", fine);
    CHECK(result == RecordResult::UnknownVehicle);
    CHECK(violations.getAll().empty());
    CHECK(fines.getAll().empty());
}

// Input safety: empty plate or location returns MissingFields and stores nothing.
TEST_CASE_FIXTURE(EnforcementFixture, "4: missing plate or location returns MissingFields") {
    Fine fine;
    RecordResult emptyPlate = controller.recordViolation(officer, "", ViolationType::NoPermit,
                                                         "Lot A", "2026-12-17 10:30", fine);
    RecordResult emptyLocation = controller.recordViolation(officer, "234abc", ViolationType::NoPermit,
                                                            "", "2026-12-17 10:30", fine);
    CHECK(emptyPlate == RecordResult::MissingFields);
    CHECK(emptyLocation == RecordResult::MissingFields);
    CHECK(violations.getAll().empty());
    CHECK(fines.getAll().empty());
}

// Input safety: malformed or out-of-range timestamps return InvalidDateTime and store nothing.
TEST_CASE_FIXTURE(EnforcementFixture, "5: bad date and time returns InvalidDateTime") {
    Fine fine;
    RecordResult badWord = controller.recordViolation(officer, "234abc", ViolationType::Overstay,
                                                      "Lot A", "hello", fine);
    RecordResult badValues = controller.recordViolation(officer, "234abc", ViolationType::Overstay,
                                                        "Lot A", "2026-13-40 99:99", fine);
    CHECK(badWord == RecordResult::InvalidDateTime);
    CHECK(badValues == RecordResult::InvalidDateTime);
    CHECK(violations.getAll().empty());
    CHECK(fines.getAll().empty());
}

// Permissions: non-officer users (such as students) cannot record violations.
TEST_CASE_FIXTURE(EnforcementFixture, "6: student cannot record a violation") {
    Fine fine;
    RecordResult result = controller.recordViolation(student, "234abc", ViolationType::WrongLot,
                                                     "Lot A", "2026-12-17 10:30", fine);
    CHECK(result == RecordResult::NotAuthorised);
    CHECK(violations.getAll().empty());
    CHECK(fines.getAll().empty());
}

// Permissions: only administrators can change penalty table amounts.
TEST_CASE_FIXTURE(EnforcementFixture, "7: non-admin cannot change penalty") {
    PenaltyResult result = controller.setPenalty(student, ViolationType::ExpiredPermit, 500.0);
    CHECK(result == PenaltyResult::NotAuthorised);
    CHECK(penalties.getAmount(ViolationType::ExpiredPermit) == doctest::Approx(200.0));
}

// Input safety: negative penalty amounts are rejected and leave the table unchanged.
TEST_CASE_FIXTURE(EnforcementFixture, "8: negative penalty amount is rejected") {
    PenaltyResult result = controller.setPenalty(admin, ViolationType::ExpiredPermit, -5.0);
    CHECK(result == PenaltyResult::InvalidAmount);
    CHECK(penalties.getAmount(ViolationType::ExpiredPermit) == doctest::Approx(200.0));
}

// Search: filters by plate, date range, or empty criteria; unused plates return an empty list.
TEST_CASE_FIXTURE(EnforcementFixture, "9: search filters by plate, date range, and empty criteria") {
    vehicles.add(Vehicle("999xyz", "suv", 6, "blue", "toyota"));

    Fine f1, f2;
    REQUIRE(controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                                       "Lot A", "2026-12-01 09:00", f1) == RecordResult::Success);
    REQUIRE(controller.recordViolation(officer, "999xyz", ViolationType::NoPermit,
                                       "Lot B", "2026-12-15 14:30", f2) == RecordResult::Success);

    CHECK(controller.search("234abc", "", "").size() == 1);
    CHECK(controller.search("", "2026-12-10", "2026-12-20").size() == 1);
    CHECK(controller.search("", "", "").size() == 2);
    CHECK(controller.search("unused", "", "").empty());
}

// Search: inverted or malformed date bounds return an empty list.
TEST_CASE_FIXTURE(EnforcementFixture, "10: search with invalid dates returns empty list") {
    Fine f1;
    REQUIRE(controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                                       "Lot A", "2026-12-10 09:00", f1) == RecordResult::Success);

    CHECK(controller.search("", "2026-12-20", "2026-12-01").empty());
    CHECK(controller.search("", "hello", "").empty());
    CHECK(controller.search("", "", "hello").empty());
}

// Queries: getFinesOf returns only fines belonging to the requested owner ID.
TEST_CASE_FIXTURE(EnforcementFixture, "11: getFinesOf returns fines for matching owner only") {
    Fine f1, f2;
    REQUIRE(controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit,
                                       "Lot A", "2026-12-10 09:00", f1) == RecordResult::Success);
    REQUIRE(controller.recordViolation(officer, "234abc", ViolationType::Overstay,
                                       "Lot A", "2026-12-11 10:00", f2) == RecordResult::Success);

    CHECK(controller.getFinesOf(5).size() == 2);
    CHECK(controller.getFinesOf(99).empty());
}

// --- Model Tests (no fixture) ---

// Serialization: Violation survives toCsv/fromCsv with all fields intact.
TEST_CASE("12: Violation CSV round trip") {
    Violation v(1, "234abc", "2026-12-17 10:30", "Lot A", ViolationType::NoPermit);
    Violation parsed = Violation::fromCsv(v.toCsv());

    CHECK(parsed.getViolationId() == 1);
    CHECK(parsed.getPlateNumber() == "234abc");
    CHECK(parsed.getDateTime() == "2026-12-17 10:30");
    CHECK(parsed.getLocation() == "Lot A");
    CHECK(parsed.getType() == ViolationType::NoPermit);
}

// Serialization: commas in a Violation location are sanitized so CSV columns stay aligned.
TEST_CASE("13: commas in Violation location are cleaned") {
    Violation v(1, "234abc", "2026-12-17 10:30", "Lot A, gate 2", ViolationType::WrongLot);
    Violation parsed = Violation::fromCsv(v.toCsv());

    CHECK(parsed.getLocation().find(',') == std::string::npos);
}

// Resilience: corrupted CSV lines fall back to default/zero IDs instead of crashing.
TEST_CASE("14: damaged CSV lines produce default/zero IDs") {
    CHECK(Violation::fromCsv("garbage").getViolationId() == 0);
    CHECK(Fine::fromCsv("1,2,3").getFineId() == 0);
}

// Lifecycle: appealability enforces the 14-day window and blocks appeals after payment.
TEST_CASE("15: Fine appeal window and payment life cycle") {
    Fine fine(1, 1, 5, 200.0, FineStatus::FineIssued, "2026-12-10");

    CHECK(fine.isAppealable("2026-12-20") == true);
    CHECK(fine.isAppealable("2026-12-30") == false);

    CHECK(fine.markPaid() == true);
    CHECK(fine.appeal("2026-12-20") == false);
}

// --- Fix: a fine must survive a save and reload (CSV round trip) ---
TEST_CASE("Fine: toCsv then fromCsv keeps every field") {
    Fine original(7, 3, 5, 250.0, FineStatus::FineIssued, "2026-12-01");
    Fine loaded = Fine::fromCsv(original.toCsv());
    CHECK(loaded.getFineId() == 7);
    CHECK(loaded.getViolationId() == 3);
    CHECK(loaded.getOwnerId() == 5);
    CHECK(loaded.getAmount() == doctest::Approx(250.0));
    CHECK(loaded.getStatus() == FineStatus::FineIssued);
    CHECK(loaded.getIssueDate() == "2026-12-01");
    CHECK(Fine::fromCsv("1,1,1,-5.0,FineIssued,2026-12-01,0").getFineId() == 0);  // negative amount is refused
}

// --- Fix: plate case, real calendar dates ---
TEST_CASE_FIXTURE(EnforcementFixture, "Violation is recorded and found whatever the plate case") {
    Fine fine;
    CHECK(controller.recordViolation(officer, "234ABC", ViolationType::NoPermit,
                                     "Lot A", "2026-12-17 10:30", fine) == RecordResult::Success);
    CHECK(fine.getOwnerId() == 5);
    CHECK(violations.getAll()[0].getPlateNumber() == "234abc");  // saved as registered
    CHECK(controller.search("234ABC", "", "").size() == 1);
    CHECK(controller.search("234abc", "", "").size() == 1);
}

TEST_CASE("Date check rejects days that do not exist") {
    CHECK(EnforcementController::isValidDate("2026-12-31"));
    CHECK(EnforcementController::isValidDate("2028-02-29"));
    CHECK_FALSE(EnforcementController::isValidDate("2026-02-31"));
    CHECK_FALSE(EnforcementController::isValidDate("2027-02-29"));
    CHECK_FALSE(EnforcementController::isValidDate("2026-04-31"));
}

// --- Fix: "blank = any" prompts must accept an empty answer, and the admin menu must offer penalties ---
namespace {
struct TypedInput {
    std::istringstream in;
    std::ostringstream out;
    std::streambuf* oldIn;
    std::streambuf* oldOut;
    explicit TypedInput(const std::string& typed)
        : in(typed), oldIn(std::cin.rdbuf(in.rdbuf())), oldOut(std::cout.rdbuf(out.rdbuf())) {}
    ~TypedInput() { std::cin.rdbuf(oldIn); std::cout.rdbuf(oldOut); }
    std::string output() const { return out.str(); }
};
}  // namespace

TEST_CASE_FIXTURE(EnforcementFixture, "Search screen accepts blank plate and dates (blank = any)") {
    Fine fine;
    controller.recordViolation(officer, "234abc", ViolationType::Overstay, "Lot A", "2026-12-17 10:30", fine);
    std::string shown;
    {
        TypedInput typed("\n\n\n");
        enforcement_view::searchViolationsScreen(controller, admin);
        shown = typed.output();
    }
    CHECK(shown.find("234abc") != std::string::npos);
}

TEST_CASE_FIXTURE(EnforcementFixture, "AT-08: the administrator menu offers Edit penalty and it works") {
    std::string shown;
    {
        TypedInput typed("3\n1\n350\n0\n");   // Edit penalty, Expired permit, 350, back
        enforcement_view::runEnforcementMenu(controller, admin);
        shown = typed.output();
    }
    CHECK(shown.find("Edit penalty") != std::string::npos);
    CHECK(shown.find("Penalty updated.") != std::string::npos);
    Fine fine;
    controller.recordViolation(officer, "234abc", ViolationType::ExpiredPermit, "Lot A", "2026-12-17 10:30", fine);
    CHECK(fine.getAmount() == doctest::Approx(350.0));
}
