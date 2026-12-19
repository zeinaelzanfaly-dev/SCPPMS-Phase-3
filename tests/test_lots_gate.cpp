#include <climits>
#include <string>
#include <vector>

#include "SeedData.h"
#include "controllers/GateController.h"
#include "controllers/LotController.h"
#include "doctest.h"
#include "models/Enums.h"
#include "models/Gate.h"
#include "models/ParkingLot.h"
#include "models/ParkingPermit.h"
#include "models/ParkingSpace.h"
#include "repositories/InMemoryRepository.h"

namespace {

// NOTE: Confirm ParkingPermit constructor parameter order against Member B's ParkingPermit.h
// (matches Naming Contract Section 4/5: constructor order = getter order).
ParkingPermit makePermit(int permitId,
                         const std::string& plate,
                         int ownerId,
                         const std::string& permitType,
                         const std::string& issueDate,
                         const std::string& expiryDate,
                         const std::string& lotId,
                         PermitStatus status) {
    return ParkingPermit(permitId, plate, ownerId, permitType,
                         issueDate, expiryDate, lotId, status, "");
}

}  // namespace

TEST_CASE("AT-05: live parking availability updates and Full state") {
    InMemoryRepository<ParkingLot> lots;
    lots.add(ParkingLot("LotA", "Main Student Lot", 50, 10, "Student", LotStatus::Available));
    lots.add(ParkingLot("LotB", "Faculty Lot", 20, 1, "Faculty", LotStatus::Available));
    LotController lotController(lots);

    REQUIRE(lotController.applyEvent("LotA", -1));
    auto lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->getAvailableSpaces() == 9);
    CHECK(lotController.availabilityText(*lotA) == "9");
    CHECK_FALSE(lotA->isFull());

    REQUIRE(lotController.applyEvent("LotA", 1));
    lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->getAvailableSpaces() == 10);

    REQUIRE(lotController.correctCount("LotA", 12));
    lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->getAvailableSpaces() == 12);
    CHECK(lotController.availabilityText(*lotA) == "12");

    REQUIRE(lotController.applyEvent("LotB", -1));
    auto lotB = lots.findById("LotB");
    REQUIRE(lotB.has_value());
    CHECK(lotB->getAvailableSpaces() == 0);
    CHECK(lotB->isFull());
    CHECK(lotB->getStatus() == LotStatus::Full);
    CHECK(lotController.availabilityText(*lotB) == "Full");

    lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotController.availabilityText(*lotA) != "Full");
}

TEST_CASE("AT-05: closed lot lifecycle and availability text") {
    InMemoryRepository<ParkingLot> lots;
    lots.add(ParkingLot("LotA", "Main Lot", 10, 4, "Student", LotStatus::Available));
    lots.add(ParkingLot("LotB", "Full Lot", 5, 0, "Faculty", LotStatus::Full));
    LotController lotController(lots);

    REQUIRE(lotController.closeLot("LotA"));
    auto lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->isClosed());
    CHECK(lotController.availabilityText(*lotA) == "Closed");
    CHECK_FALSE(lotController.closeLot("LotA"));
    CHECK_FALSE(lotController.applyEvent("LotA", -1));

    REQUIRE(lotController.reopenLot("LotA"));
    lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->getStatus() == LotStatus::Available);
    CHECK_FALSE(lotController.reopenLot("LotA"));

    REQUIRE(lotController.closeLot("LotB"));
    REQUIRE(lotController.reopenLot("LotB"));
    auto lotB = lots.findById("LotB");
    REQUIRE(lotB.has_value());
    CHECK(lotB->getStatus() == LotStatus::Full);
    CHECK(lotController.availabilityText(*lotB) == "Full");
}

TEST_CASE("AT-05: ParkingSpace occupancy state transitions") {
    ParkingSpace space(101, "LotA", "Student", true, false);
    CHECK(space.getSpaceId() == 101);
    CHECK(space.getLotId() == "LotA");
    CHECK(space.getZoneType() == "Student");
    CHECK(space.isReserved());
    CHECK(space.isFree());
    CHECK_FALSE(space.isOccupied());

    CHECK(space.setOccupied(true));
    CHECK(space.isOccupied());
    CHECK_FALSE(space.isFree());
    CHECK_FALSE(space.setOccupied(true));
    CHECK(space.setOccupied(false));
    CHECK(space.isFree());
}

TEST_CASE("AT-05: bad input and damaged CSV lines") {
    InMemoryRepository<ParkingLot> lots;
    lots.add(ParkingLot("LotA", "Main Lot", 10, 5, "Student", LotStatus::Available));
    LotController lotController(lots);

    CHECK_FALSE(lotController.applyEvent("", -1));
    CHECK_FALSE(lotController.applyEvent("NoSuchLot", -1));
    CHECK_FALSE(lotController.applyEvent("LotA,B", -1));
    CHECK_FALSE(lotController.applyEvent("LotA", 0));
    CHECK_FALSE(lotController.applyEvent("LotA", -6));
    CHECK_FALSE(lotController.applyEvent("LotA", 6));
    CHECK_FALSE(lotController.applyEvent("LotA", INT_MAX));
    CHECK_FALSE(lotController.applyEvent("LotA", INT_MIN));

    CHECK_FALSE(lotController.correctCount("", 3));
    CHECK_FALSE(lotController.correctCount("Unknown", 3));
    CHECK_FALSE(lotController.correctCount("LotA", -1));
    CHECK_FALSE(lotController.correctCount("LotA", 11));
    CHECK_FALSE(lotController.closeLot(""));
    CHECK_FALSE(lotController.reopenLot("Unknown"));

    auto lotA = lots.findById("LotA");
    REQUIRE(lotA.has_value());
    CHECK(lotA->getAvailableSpaces() == 5);

    // CSV round-trip
    const std::string csvLine = lotA->toCsv();
    const ParkingLot restored = ParkingLot::fromCsv(csvLine);
    CHECK(restored.getLotId() == "LotA");
    CHECK(restored.getName() == "Main Lot");
    CHECK(restored.getCapacity() == 10);
    CHECK(restored.getAvailableSpaces() == 5);
    CHECK(restored.getZoneType() == "Student");
    CHECK(restored.getStatus() == LotStatus::Available);

    // Damaged CSV lines never throw and return empty-ID sentinel
    CHECK(ParkingLot::fromCsv("").getId().empty());
    CHECK(ParkingLot::fromCsv("only,three,fields").getId().empty());
    CHECK(ParkingLot::fromCsv("a,b,10,5,z,Available,extra").getId().empty());
    CHECK(ParkingLot::fromCsv("LotA,Main,abc,5,Student,Available").getId().empty());
    CHECK(ParkingLot::fromCsv("LotA,Main,10,99,Student,Available").getId().empty());
    CHECK(ParkingLot::fromCsv("LotA,Main,-5,0,Student,Available").getId().empty());
    CHECK(ParkingLot::fromCsv("LotA,Main,10,5,Student,Bogus").getId().empty());
    CHECK(ParkingLot::fromCsv("LotA,Main,10,5,Student,Available\nBad").getId().empty());
}

TEST_CASE("AT-06: electronic gate access verification") {
    InMemoryRepository<ParkingLot> lots;
    lots.add(ParkingLot("LotA", "Main Student Lot", 50, 10, "Student", LotStatus::Available));
    lots.add(ParkingLot("LotB", "Faculty Lot", 30, 5, "Faculty", LotStatus::Available));

    InMemoryRepository<ParkingPermit> permits;
    permits.add(makePermit(1, "234abc", 1, "Semester", "2026-09-01", "2027-01-31", "LotA", PermitStatus::Active));
    permits.add(makePermit(2, "567xyz", 2, "Semester", "2026-01-01", "2026-05-31", "LotA", PermitStatus::Expired));
    permits.add(makePermit(3, "345ghi", 3, "Guest", "2026-12-18", "2026-12-19", "LotA", PermitStatus::Active));

    GateController gateController(permits, lots);
    const std::string today = "2026-12-18";

    const AccessDecision d1 = gateController.requestEntry("234abc", "LotA", today);
    CHECK(d1.approved);
    CHECK(d1.reason.empty());
    CHECK(lots.findById("LotA")->getAvailableSpaces() == 9);

    const AccessDecision d2 = gateController.requestEntry("345ghi", "LotA", today);
    CHECK(d2.approved);
    CHECK(d2.reason.empty());
    CHECK(lots.findById("LotA")->getAvailableSpaces() == 8);

    const AccessDecision d3 = gateController.requestEntry("567xyz", "LotA", today);
    CHECK_FALSE(d3.approved);
    CHECK(d3.reason == "permit expired");
    CHECK(lots.findById("LotA")->getAvailableSpaces() == 8);

    const AccessDecision d4 = gateController.requestEntry("890def", "LotA", today);
    CHECK_FALSE(d4.approved);
    CHECK(d4.reason == "no valid permit or guest pass");
    CHECK(lots.findById("LotA")->getAvailableSpaces() == 8);

    const AccessDecision d5 = gateController.requestEntry("234abc", "LotB", today);
    CHECK_FALSE(d5.approved);
    CHECK(d5.reason == "permit not valid for this lot");
    CHECK(lots.findById("LotB")->getAvailableSpaces() == 5);
}

TEST_CASE("AT-06: closed lot, full lot, precedence, and bad input") {
    InMemoryRepository<ParkingLot> lots;
    lots.add(ParkingLot("LotA", "Closed Lot", 10, 5, "Student", LotStatus::Closed));
    lots.add(ParkingLot("LotB", "Full Lot", 10, 0, "Student", LotStatus::Full));
    lots.add(ParkingLot("LotC", "Open Lot", 10, 5, "Student", LotStatus::Available));

    InMemoryRepository<ParkingPermit> permits;
    permits.add(makePermit(1, "111aaa", 1, "Semester", "2026-09-01", "2027-01-31", "LotA", PermitStatus::Active));
    permits.add(makePermit(2, "222bbb", 2, "Semester", "2026-09-01", "2027-01-31", "LotB", PermitStatus::Active));
    // Active permit for LotC + old expired permit for LotA
    permits.add(makePermit(3, "333ccc", 3, "Semester", "2025-01-01", "2025-05-31", "LotA", PermitStatus::Expired));
    permits.add(makePermit(4, "333ccc", 3, "Semester", "2026-09-01", "2027-01-31", "LotC", PermitStatus::Active));
    // Active status whose expiryDate is already in the past
    permits.add(makePermit(5, "444ddd", 4, "Semester", "2026-01-01", "2026-06-01", "LotC", PermitStatus::Active));

    GateController gateController(permits, lots);
    const std::string today = "2026-12-18";

    const AccessDecision closedDec = gateController.requestEntry("111aaa", "LotA", today);
    CHECK_FALSE(closedDec.approved);
    CHECK(closedDec.reason == "lot closed");

    const AccessDecision fullDec = gateController.requestEntry("222bbb", "LotB", today);
    CHECK_FALSE(fullDec.approved);
    CHECK(fullDec.reason == "Full");
    CHECK(lots.findById("LotB")->getAvailableSpaces() == 0);

    const AccessDecision renewedDec = gateController.requestEntry("333ccc", "LotC", today);
    CHECK(renewedDec.approved);

    const AccessDecision pastActiveDec = gateController.requestEntry("444ddd", "LotC", today);
    CHECK_FALSE(pastActiveDec.approved);
    CHECK(pastActiveDec.reason == "permit expired");

    // Bad inputs
    CHECK_FALSE(gateController.requestEntry("", "LotC", today).approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "", today).approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "Unknown", today).approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "LotC", "").approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "LotC", "not-a-date").approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "LotC", "2026-13-01").approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "LotC", "2026-02-30").approved);
    CHECK_FALSE(gateController.requestEntry("333ccc", "LotC", "2026/12/18").approved);
}

TEST_CASE("AT-05: SeedData populates initial lots only when empty") {
    InMemoryRepository<ParkingLot> lots;
    seed_data::seedLots(lots);
    CHECK(lots.getAll().size() == 3);
    CHECK(lots.findById("LotA")->getCapacity() == 50);
    CHECK(lots.findById("LotA")->getAvailableSpaces() == 10);
    CHECK(lots.findById("LotB")->getAvailableSpaces() == 1);
    CHECK(lots.findById("LotC")->getAvailableSpaces() == 20);

    // Second call must not duplicate rows
    seed_data::seedLots(lots);
    CHECK(lots.getAll().size() == 3);
}

// --- Fix: the gate must not care about plate case ---
TEST_CASE("Gate: plate is matched ignoring case") {
    Gate gate(1, "ANPR");
    std::vector<ParkingPermit> permits = {
        ParkingPermit(1, "234abc", 5, "Semester", "2026-01-01", "2026-12-31", "LotA",
                      PermitStatus::Active, "")};
    CHECK(gate.verifyAccess("234ABC", "LotA", "2026-06-01", permits).approved);
    CHECK_FALSE(gate.verifyAccess("234ABC", "LotB", "2026-06-01", permits).approved);
}
