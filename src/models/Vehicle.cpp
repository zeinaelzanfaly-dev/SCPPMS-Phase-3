#include <iostream>
#include "Vehicle.h"
using namespace std;

//constructor
Vehicle(const std::string& plate, const std::string& vehicleType, int ownerId, const std::string& color="" ,const std::string& model=""):
plateNumber_(plate),vehicleType_(vehicleType),ownerId_(ownerId),color_(color),model_(model){}

//getters
string Vehicle::getPlateNumber()const {return plateNumber;}
string Vehcile::getVehicleType()const {return vehicleType;}
int Vehicle::getOwnerId()const {return ownerId;}
string Vehicle::getColor()const {return color;}
string Vehicle::getModel()const {return model;}

using namespace std;

bool Vehicle::hasRequiredFields() const {
    return !plateNumber_.empty() && !vehicleType_.empty() && ownerId_ > 0 &&
           plateNumber_.find(',') == string::npos &&
           vehicleType_.find(',') == string::npos &&
           color_.find(',') == string::npos &&
           model_.find(',') == string::npos;
}

bool Vehicle::isPlateUnique(const string& plate, const vector<Vehicle>& vehicles) {
    string target = plate;
    for (char& c : target) c = tolower(c);

    for (const Vehicle& v : vehicles) {
        string current = v.getPlateNumber();
        for (char& c : current) c = tolower(c);
        if (current == target) return false;
    }
    return true;
}

string Vehicle::toCsv() const {
    return plateNumber_ + "," + vehicleType_ + "," + to_string(ownerId_) + "," + color_ + "," + model_;
}

Vehicle Vehicle::fromCsv(const string& line) {
    stringstream ss(line);
    string plate, type, ownerStr, color, model;
    getline(ss, plate, ',');
    getline(ss, type, ',');
    getline(ss, ownerStr, ',');
    getline(ss, color, ',');
    getline(ss, model, ',');
    return Vehicle(plate, type, stoi(ownerStr), color, model);
}
