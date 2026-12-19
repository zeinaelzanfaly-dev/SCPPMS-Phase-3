#ifndef SEED_DATA_H
#define SEED_DATA_H

#include "models/ParkingLot.h"
#include "repositories/IRepository.h"
#include "repositories/UserRepository.h"

namespace seed_data {

// Seeds default campus lots (matching AT-05 and AT-06 preconditions)
// only if the repository is currently empty.
void seedLots(IRepository<ParkingLot>& lots);

// Adds the four demo accounts (student_2025, faculty_1, officer_1, admin_1) that are not
// stored yet, then saves. Accounts that already exist are left untouched, so a fresh clone
// can log in and an existing users.csv is never overwritten.
void seedUsers(UserRepository& users);

}  // namespace seed_data

#endif