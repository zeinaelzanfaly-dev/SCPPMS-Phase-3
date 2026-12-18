// repositories/UserRepository.h (Member A, FR1): polymorphic user store (CSV-backed, or memory-only with an
// empty path). Used by AuthController; main.cpp and SeedData (Member C) create and fill it.

#include "models/Vehicle.h"
#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool isBlank(const std::string& s) {
    for (char c : s) {
        if (!std::isspace(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

bool hasCsvBreaker(const std::string& s) {
    return s.find_first_of(",\r\n") != std::string::npos;
}

// Keeps empty fields, including trailing ones: "a,b,," -> {"a","b","",""}.
std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string::size_type start = 0;
    for (;;) {
        const std::string::size_type pos = line.find(',', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

int parseInt(const std::string& s) {
    if (s.empty()) return 0;
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    return (*end == '\0') ? static_cast<int>(v) : 0;
}

} // namespace

Vehicle::Vehicle(const std::string& plate, const std::string& vehicleType, int ownerId,
                 const std::string& color, const std::string& model)
    : plateNumber_(plate),
      vehicleType_(vehicleType),
      ownerId_(ownerId),
      color_(color),
      model_(model) {}

std::string Vehicle::getPlateNumber() const { return plateNumber_; }
std::string Vehicle::getVehicleType() const { return vehicleType_; }
int Vehicle::getOwnerId() const { return ownerId_; }
std::string Vehicle::getColor() const { return color_; }
std::string Vehicle::getModel() const { return model_; }
std::string Vehicle::getId() const { return plateNumber_; }

bool Vehicle::hasRequiredFields() const {
    return !isBlank(plateNumber_) && !isBlank(vehicleType_) && ownerId_ > 0 &&
           !hasCsvBreaker(plateNumber_) && !hasCsvBreaker(vehicleType_) &&
           !hasCsvBreaker(color_) && !hasCsvBreaker(model_);
}

bool Vehicle::isPlateUnique(const std::string& plate, const std::vector<Vehicle>& vehicles) {
    const std::string target = toLower(plate);
    for (const Vehicle& v : vehicles) {
        if (toLower(v.getPlateNumber()) == target) return false;
    }
    return true;
}

std::string Vehicle::toCsv() const {
    return plateNumber_ + "," + vehicleType_ + "," + std::to_string(ownerId_) + "," +
           color_ + "," + model_;
}

Vehicle Vehicle::fromCsv(const std::string& line) {
    std::string clean = line;
    while (!clean.empty() && (clean.back() == '\r' || clean.back() == '\n')) clean.pop_back();

    std::vector<std::string> f = splitFields(clean);
    f.resize(5); // missing trailing fields become empty
    return Vehicle(f[0], f[1], parseInt(f[2]), f[3], f[4]);
}
