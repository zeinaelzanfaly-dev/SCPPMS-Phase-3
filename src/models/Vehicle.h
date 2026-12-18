#ifndef VEHICLE_H
#define VEHICLE_H
#include <string>


class Vehicle
{
private:
    std::string plateNumber_;
    std::string vehicleType_;
    int ownerId_;
    std::string color_;
    std::string model_;
public:
    //constructor
    Vehicle(const std::string& plate, const std::string& vehicleType, int ownerId, const std::string& color="" ,const std::string& model="");
    //in .cpp: plateNumber_(plate),vehicleType_(vehicleType),ownerId_(ownerId),color_(color),model_(model){}

    //getters
    std::string getPlateNumber()const;
    std::string getVehicleType()const;
    int getOwnerId()const;
    std::string getColor()const;
    std::string getModel()const;

    bool hasRequiredFields()const;
    static bool isPlateUnique(const std::string& plate, const std::vector<Vehicle>& vehicles); // Uses a vector (dynamic list) of Vehicle objects to check if the plate is not already taken.
    std::string toCsv()const;
    static Vehicle fromCsv(const std::string& line);

};

#endif //VEHICLE_H
