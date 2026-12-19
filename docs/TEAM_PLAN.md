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
- **Member A (19 files):** `User.h`, `User.cpp`, `Student.h`, `FacultyMember.h`, `Vehicle.h`, `Vehicle.cpp`, `AuthController.h`, `AuthController.cpp`, `VehicleController.h`, `VehicleController.cpp`, `VehicleView.h`, `VehicleView.cpp`, `AuthView.h`, `AuthView.cpp`, `UserRepository.h`, `UserRepository.cpp`, `Hash.h`, `test_auth.cpp`, `test_vehicle.cpp`
- **Member B (19 files):** `ParkingPermit.h`, `ParkingPermit.cpp`, `GuestPass.h`, `GuestPass.cpp`, `ParkingAdministrator.h`, `Enums.h`, `PermitController.h`, `PermitController.cpp`, `PermitView.h`, `PermitView.cpp`, `IRepository.h`, `InMemoryRepository.h`, `CsvRepository.h`, `Date.h`, `Csv.h`, `Text.h`, `test_permits.cpp`, `test_repositories.cpp`, `test_main.cpp`
- **Member C (19 files):** `ParkingLot.h`, `ParkingLot.cpp`, `ParkingSpace.h`, `Gate.h`, `Gate.cpp`, `LotController.h`, `LotController.cpp`, `GateController.h`, `GateController.cpp`, `ConsoleView.h`, `ConsoleView.cpp`, `LotView.h`, `LotView.cpp`, `main.cpp`, `SeedData.h`, `SeedData.cpp`, `CMakeLists.txt`, `Makefile`, `test_lots_gate.cpp`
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