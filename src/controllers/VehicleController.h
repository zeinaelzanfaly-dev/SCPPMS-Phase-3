// controllers/VehicleController.h (Member A, FR2): vehicle registration use case. Declares RegisterResult.
// Takes IRepository<Vehicle>& (Dependency Inversion); called by VehicleView and read by Members B, C and D.
#pragma once

#include <vector>
#include "models/Vehicle.h"
#include "repositories/IRepository.h"
enum class RegisterResult {
    Success,
    MissingFields,
    DuplicatePlate,
    LimitReached
};
class VehicleController {
public:
    static constexpr int MAX_VEHICLES_PER_USER = 2;
    explicit VehicleController(IRepository<Vehicle>& vehicles);
    RegisterResult registerVehicle(const Vehicle& vehicle);
    std::vector<Vehicle> getVehiclesOf(int ownerId) const;
private:
    IRepository<Vehicle>& vehicles_;
};
