#include "SeedData.h"

#include <memory>

#include "models/Enums.h"
#include "models/FacultyMember.h"
#include "models/ParkingAdministrator.h"
#include "models/SecurityOfficer.h"
#include "models/Student.h"
#include "util/Hash.h"

namespace seed_data {

void seedLots(IRepository<ParkingLot>& lots) {
    if (!lots.getAll().empty()) {
        return;
    }

    // Matches AT-05 preconditions: LotA starts 10/50, LotB starts 1/30.
    // LotC provides a dedicated visitor lot.
    lots.add(ParkingLot("LotA", "Main Student Lot", 50, 10, "Student", LotStatus::Available));
    lots.add(ParkingLot("LotB", "Faculty Lot", 30, 1, "Faculty", LotStatus::Available));
    lots.add(ParkingLot("LotC", "Visitor Lot", 20, 20, "Visitor", LotStatus::Available));
}

void seedUsers(UserRepository& users) {
    bool added = false;
    added |= users.add(std::make_unique<Student>(
        1, "Student Demo", "student_2025@cu.edu.eg", hashPassword("Pass@2025"),
        0, false, "", "S2025001", false));
    added |= users.add(std::make_unique<FacultyMember>(
        2, "Faculty Demo", "faculty_1@cu.edu.eg", hashPassword("Faculty@1"),
        0, false, "", "F0001", "Engineering"));
    added |= users.add(std::make_unique<SecurityOfficer>(
        3, "Officer Demo", "officer_1@cu.edu.eg", hashPassword("Officer@1"),
        "B-100", "LotA"));
    added |= users.add(std::make_unique<ParkingAdministrator>(
        4, "Admin Demo", "admin_1@cu.edu.eg", hashPassword("Admin@1")));
    if (added) {
        users.save();
    }
}

}  // namespace seed_data