// controllers/VehicleController.cpp (Member A, FR2): vehicle registration rules (required fields,
// max 2 vehicles per owner, unique plate) on top of IRepository<Vehicle>. No printing here.

#include "controllers/VehicleController.h"

// Initializes the controller with a reference to the vehicle repository.
VehicleController::VehicleController(IRepository<Vehicle>& vehicles)
    : vehicles_(vehicles) {}

// Validates a vehicle's required fields, owner vehicle limit, and plate uniqueness
// before storing it; returns the corresponding RegisterResult without throwing.
RegisterResult VehicleController::registerVehicle(const Vehicle& vehicle) {
    if (!vehicle.hasRequiredFields()) {
        return RegisterResult::MissingFields;
    }

    if (static_cast<int>(getVehiclesOf(vehicle.getOwnerId()).size()) >= MAX_VEHICLES_PER_USER) {
        return RegisterResult::LimitReached;
    }

    if (!Vehicle::isPlateUnique(vehicle.getPlateNumber(), vehicles_.getAll())) {
        return RegisterResult::DuplicatePlate;
    }

    vehicles_.add(vehicle);
    return RegisterResult::Success;
}

// Returns all vehicles currently stored in the repository that belong to ownerId.
std::vector<Vehicle> VehicleController::getVehiclesOf(int ownerId) const {
    std::vector<Vehicle> result;
    for (const Vehicle& v : vehicles_.getAll()) {
        if (v.getOwnerId() == ownerId) {
            result.push_back(v);
        }
    }
    return result;
}
