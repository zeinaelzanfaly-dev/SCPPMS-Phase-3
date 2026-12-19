// models/Vehicle.h (Member A, FR2): a registered vehicle (plate, type, owner, colour, model).
// Linked to its owner by ownerId only. Stored through IRepository<Vehicle>, validated by
// VehicleController, and read by Member B (permits), C (gate) and D (violations).
#pragma once

#include <string>
#include <vector>

class Vehicle {
private:
    std::string plateNumber_;
    std::string vehicleType_;
    int ownerId_;
    std::string color_;
    std::string model_;

public:
    Vehicle(const std::string& plate, const std::string& vehicleType, int ownerId,
            const std::string& color = "", const std::string& model = "");

    std::string getPlateNumber() const;
    std::string getVehicleType() const;
    int getOwnerId() const;
    std::string getColor() const;
    std::string getModel() const;
    std::string getId() const; // the plate, exactly as registered

    bool hasRequiredFields() const;

    // Case-insensitive: "ABC123" and "abc123" are the same plate.
    static bool isPlateUnique(const std::string& plate, const std::vector<Vehicle>& vehicles);

    std::string toCsv() const; // plate,type,ownerId,color,model
    static Vehicle fromCsv(const std::string& line);
};
