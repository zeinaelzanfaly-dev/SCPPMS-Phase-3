# Fixes after the Phase 3 code review

| # | Problem | Fix | Files |
|---|---|---|---|
| 1 | Saved fines never loaded back: `Fine::fromCsv` had its amount check inverted, so every valid fine became an empty fine and was dropped on restart. | Condition is now `!isfinite(amount) \|\| amount < 0`. Test: Fine CSV round trip. | `models/Fine.cpp` |
| 2 | Administrators could not edit penalties: the menu tested `canRecordViolations()` before the admin role, and admins can record violations. | Admin is checked first and gets Record / Search / Edit penalty. `EnforcementView.h` declaration of `searchViolationsScreen` matched to the real one. | `views/EnforcementView.cpp/.h` |
| 3 | `officer_1` and `admin_1` could not log in: `ParkingAdministrator` was abstract (no `extraFields`, protected constructor) and `UserRepository::parseUser` had both roles commented out. | Public constructor and `extraFields()` for the admin; Security and Administrator cases enabled. | `models/ParkingAdministrator.h`, `repositories/UserRepository.cpp` |
| 4 | A fresh clone had no users (`data/*.csv` is git-ignored and nothing seeded accounts). | `seed_data::seedUsers` adds the four demo accounts that are missing, called from `main.cpp`. | `SeedData.h/.cpp`, `main.cpp` |
| 5 | Plates were compared case-sensitively in permits, gate and violations, but case-insensitively at registration. | `samePlate()` / `plateKey()` in `util/Text.h`, used in `PermitController`, `Gate`, `EnforcementController`. Plates are stored as registered. | `util/Text.h`, controllers, `models/Gate.cpp` |
| 6 | `make test` did not compile (`TestStudent` was abstract). | Explicit constructor and `extraFields()` in the test helper. | `tests/test_permits.cpp` |
| 7 | "blank = any" prompts could not accept a blank answer (`console::prompt` rejects empty input). | New `console::promptOptional`, used by the violation search and the gate date prompt. | `views/ConsoleView.*`, `EnforcementView.cpp`, `LotView.cpp` |
| 8 | `2026-02-31` passed date validation. | Days per month and leap years are checked. | `controllers/EnforcementController.cpp` |
| 9 | Menu keys jumped 5, 9, 0 and the prompt said `0-9`. | Logout is now 6, prompt range is `0-6`. | `main.cpp` |
| 10 | Cosmetics: empty model printed `Model:`; vehicle type spelling varied; wrong header comment in `Vehicle.cpp`. | `-` for empty fields, type stored as `Sedan`, comment corrected. | `views/VehicleView.cpp`, `models/Vehicle.cpp` |
| 11 | Build files were committed (`.o`, `.exe`, `.layout`, `.depend`, `MemberC_.zip`). | Removed; `.gitignore` extended. | `.gitignore` |

New tests: Fine round trip, plate case in permits / gate / violations, real calendar dates, seeded logins for all four roles (including save and reload), blank search, admin Edit penalty menu. Total: 67 test cases, all passing.

## Known gaps (not bugs, not implemented)

- FR7 automatic violation when a permit expires while the car is still inside a lot. The system counts free spaces per lot but does not track which plates are inside, so there is nothing to trigger it. Only the manual officer path exists.
- No console screens to pay or appeal a fine (`Fine::markPaid` and `Fine::appeal` exist and are unit-tested).
- The gate screen asks for "today" instead of reading the system date (useful for AT-06 testing).
