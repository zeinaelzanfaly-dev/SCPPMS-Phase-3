// tests/test_vehicle.cpp (Member A, AT-02 / FR2): checks vehicle registration, missing fields, case-insensitive
// duplicate plates, the 2-vehicle limit, owner isolation and the CSV round trip. Uses doctest (Member D).

#include "doctest.h"

#include <string>
#include <vector>

#include "controllers/VehicleController.h"
#include "models/Vehicle.h"
#include "repositories/InMemoryRepository.h"

// Checks AT-02: valid registration saves the vehicle linked to the owner with all fields intact.
TEST_CASE("AT-02: register a vehicle") {
    InMemoryRepository<Vehicle> repo;
    VehicleController controller(repo);

    Vehicle v("234abc", "sedan", 1, "red", "fiat");
    CHECK(controller.registerVehicle(v) == RegisterResult::Success);

    std::vector<Vehicle> owned = controller.getVehiclesOf(1);
    REQUIRE(owned.size() == 1);
    CHECK(owned[0].getPlateNumber() == "234abc");
    CHECK(owned[0].getVehicleType() == "sedan");
    CHECK(owned[0].getOwnerId() == 1);
    CHECK(owned[0].getColor() == "red");
    CHECK(owned[0].getModel() == "fiat");
    CHECK(repo.getAll().size() == 1);
}

// Checks AT-02 negative cases: missing fields, case-insensitive duplicate plates, and 2-vehicle limit.
TEST_CASE("AT-02: rejected registrations change nothing") {
    InMemoryRepository<Vehicle> repo;
    VehicleController controller(repo);

    CHECK(controller.registerVehicle(Vehicle("234abc", "sedan", 1, "red", "fiat")) ==
          RegisterResult::Success);

    // Blank plate or missing type must be rejected without modifying the repository
    CHECK(controller.registerVehicle(Vehicle("", "sedan", 1)) == RegisterResult::MissingFields);
    CHECK(controller.registerVehicle(Vehicle("999xyz", "", 1)) == RegisterResult::MissingFields);
    CHECK(repo.getAll().size() == 1);

    // Duplicate plate check is case-insensitive
    CHECK(controller.registerVehicle(Vehicle("234ABC", "suv", 2)) == RegisterResult::DuplicatePlate);
    CHECK(repo.getAll().size() == 1);

    // Second vehicle for owner 1 is allowed; third vehicle hits the limit
    CHECK(controller.registerVehicle(Vehicle("111aaa", "suv", 1)) == RegisterResult::Success);
    CHECK(controller.registerVehicle(Vehicle("222bbb", "suv", 1)) == RegisterResult::LimitReached);
    CHECK(repo.getAll().size() == 2);
}

// Checks that getVehiclesOf returns only vehicles belonging to the requested owner (NFR5).
TEST_CASE("VehicleController: owner isolation") {
    InMemoryRepository<Vehicle> repo;
    VehicleController controller(repo);

    CHECK(controller.registerVehicle(Vehicle("111aaa", "sedan", 1)) == RegisterResult::Success);
    CHECK(controller.registerVehicle(Vehicle("222bbb", "suv", 2)) == RegisterResult::Success);

    std::vector<Vehicle> owner1Vehicles = controller.getVehiclesOf(1);
    REQUIRE(owner1Vehicles.size() == 1);
    CHECK(owner1Vehicles[0].getPlateNumber() == "111aaa");

    std::vector<Vehicle> owner2Vehicles = controller.getVehiclesOf(2);
    REQUIRE(owner2Vehicles.size() == 1);
    CHECK(owner2Vehicles[0].getPlateNumber() == "222bbb");
}

// Checks CSV serialization round-trip with both full and empty optional fields.
TEST_CASE("Vehicle CSV round trip") {
    Vehicle full("234abc", "sedan", 1, "red", "fiat");
    CHECK(Vehicle::fromCsv(full.toCsv()).toCsv() == full.toCsv());

    Vehicle optionalEmpty("567xyz", "suv", 2);
    CHECK(Vehicle::fromCsv(optionalEmpty.toCsv()).toCsv() == optionalEmpty.toCsv());
}
