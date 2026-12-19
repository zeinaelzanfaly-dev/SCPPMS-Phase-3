# SCPPMS
SCPPMS, Smart Campus Parking & Permit Management System (Phase 3 prototype, C++17).

## Team
- Member A (Zeina Desouki): Accounts, authentication, password hashing, and vehicle management (FR1, FR2, NFR3, NFR5).
- Member B (Mohamed Hani): Permits, guest passes, shared enums/utilities, and repository/CSV storage foundation (FR3, FR4).
- Member C (Ali Amr): Parking lots, spaces, gate access verification, seed data, build files, and `main.cpp` app shell (FR5, FR6).
- Member D (Zeina Elzanfaly): Violations, fines, editable penalty table, enforcement tests, and project/docs files (FR7, FR8).

## How the project is organised
- `models/`: Domain entities, enums, and state rules (users, vehicles, permits, lots, gates, violations, fines, penalty table).
- `controllers/`: Use-case logic and repository-backed workflows with no console I/O.
- `views/`: Console menus and prompts (the only layer using `cin` and `cout`).
- `tests/`: Unit and acceptance test suites (`doctest`) plus repository/module test runners.
- `data/`: Local CSV storage files and `.gitkeep` placeholder for runtime persistence.

## How to build and run
- CMake:
  ```bash
  cmake -S . -B build
  cmake --build build
  ./build/scppms
  ```
- Makefile:
  ```bash
  make
  ./scppms
  ```

## How to run the tests
- CMake/CTest (`SCPPMS_AcceptanceTests`):
  ```bash
  ctest --test-dir build --output-on-failure
  ```
- Makefile:
  ```bash
  make test
  ```

## Where the documents are
- [SOLID Design](docs/SOLID_design.md)
- [Team Plan](docs/TEAM_PLAN.md)
- [Manual Tests](docs/manual_tests.md)