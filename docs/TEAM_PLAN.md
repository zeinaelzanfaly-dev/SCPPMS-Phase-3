# SCPPMS Team Plan

Defines who owns which Phase 3 C++17 modules, the branch and file rules we follow, how changes reach `main` via pull requests, and each member's cross-module dependencies.

## Team
| Member | Name | Branch | Area |
| :--- | :--- | :--- | :--- |
| A | Zeina Desouki | `memberA-accounts` | accounts and vehicles |
| B | Mohamed Hani | `memberB-permits` | permits and storage |
| C | Ali Amr | `memberC-gate-lot` | lots, gate and app shell |
| D | Zeina Elzanfaly | `memberD-enforcement` | violations, fines, enforcement |

## Files per member
- **Member A (19 files):**
  - `src/models/User.h`, `src/models/User.cpp`
  - `src/models/Student.h`, `src/models/FacultyMember.h`
  - `src/models/Vehicle.h`, `src/models/Vehicle.cpp`
  - `src/controllers/AuthController.h`, `src/controllers/AuthController.cpp`
  - `src/controllers/VehicleController.h`, `src/controllers/VehicleController.cpp`
  - `src/views/AuthView.h`, `src/views/AuthView.cpp`
  - `src/views/VehicleView.h`, `src/views/VehicleView.cpp`
  - `src/repositories/UserRepository.h`, `src/repositories/UserRepository.cpp`
  - `src/util/Hash.h`
  - `tests/test_auth.cpp`, `tests/test_vehicle.cpp`
- **Member B (19 files):**
  - `src/models/ParkingPermit.h`, `src/models/ParkingPermit.cpp`
  - `src/models/GuestPass.h`, `src/models/GuestPass.cpp`
  - `src/models/ParkingAdministrator.h`, `src/models/Enums.h`
  - `src/controllers/PermitController.h`, `src/controllers/PermitController.cpp`
  - `src/views/PermitView.h`, `src/views/PermitView.cpp`
  - `src/repositories/IRepository.h`, `src/repositories/InMemoryRepository.h`, `src/repositories/CsvRepository.h`
  - `src/util/Date.h`, `src/util/Csv.h`, `src/util/Text.h`
  - `tests/test_permits.cpp`, `tests/test_repositories.cpp`, `tests/test_main.cpp`
- **Member C (19 files):**
  - `src/models/ParkingLot.h`, `src/models/ParkingLot.cpp`, `src/models/ParkingSpace.h`
  - `src/models/Gate.h`, `src/models/Gate.cpp`
  - `src/controllers/LotController.h`, `src/controllers/LotController.cpp`
  - `src/controllers/GateController.h`, `src/controllers/GateController.cpp`
  - `src/views/ConsoleView.h`, `src/views/ConsoleView.cpp`
  - `src/views/LotView.h`, `src/views/LotView.cpp`
  - `src/main.cpp`, `src/SeedData.h`, `src/SeedData.cpp`
  - `CMakeLists.txt`, `Makefile`
  - `tests/test_lots_gate.cpp`
- **Member D (18 files):**
  - `src/models/Violation.h`, `src/models/Violation.cpp`
  - `src/models/Fine.h`, `src/models/Fine.cpp`
  - `src/models/PenaltyTable.h`, `src/models/SecurityOfficer.h`
  - `src/controllers/EnforcementController.h`, `src/controllers/EnforcementController.cpp`
  - `src/views/EnforcementView.h`, `src/views/EnforcementView.cpp`
  - `tests/test_enforcement.cpp`, `tests/doctest.h`
  - `README.md`, `.gitignore`, `data/.gitkeep`
  - `docs/SOLID_design.md`, `docs/TEAM_PLAN.md`, `docs/manual_tests.md`

## Working rules
- Everyone works only on their own branch and never pushes to `main` directly
- Everyone edits only their own files; if another member's file needs a change, ask that member
- Names follow the naming contract, and header guards use `#ifndef` with the `FILE_NAME_H` pattern
- Changes reach `main` through pull requests

## Dependencies
- **Member A:** needs B's shared foundation (`Enums.h`, repository interfaces/helpers, `Date.h`, `Csv.h`, `Text.h`)
- **Member B:** delivers the shared foundation (`Enums.h`, `IRepository.h`, `InMemoryRepository.h`, `CsvRepository.h`, `Date.h`, `Csv.h`, `Text.h`); `PermitController` depends on `IRepository<Vehicle>&`
- **Member C:** needs B's foundation (`Enums.h`, repositories, `Date.h`, `Csv.h`), A's user/vehicle types if referenced in seed/menu wiring, and integrates each module's `run*Menu` in `main.cpp`
- **Member D:** needs B's `Enums.h` and repositories, A's `User` and `Vehicle`, and C's `ConsoleView` and `main.cpp`