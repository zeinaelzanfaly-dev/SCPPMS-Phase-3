# SOLID Design — SCPPMS

This document explains how the SCPPMS Phase 3 prototype applies the SOLID principles across the whole team. It covers accounts and vehicles (Member A), permits and storage (Member B), lots, gates, and the app shell (Member C), and violations, fines, and enforcement (Member D).

## Single Responsibility Principle (SRP)
- Each class has one clear job instead of mixing storage, rules, and console I/O.
- Models (`User`, `Vehicle`, `ParkingPermit`, `ParkingLot`, `Violation`, `Fine`, `PenaltyTable`) hold data and state rules; controllers (`AuthController`, `VehicleController`, `PermitController`, `LotController`, `GateController`, `EnforcementController`) handle use cases without printing; views (`AuthView`, `VehicleView`, `PermitView`, `LotView`, `EnforcementView`, `ConsoleView`) handle all input and output; `main.cpp` only wires dependencies and menus.
- Keeps every module small, readable, and straightforward to test or defend in discussion.

## Open/Closed Principle (OCP)
- Components should support extension by adding new code rather than editing tested logic.
- New roles extend `User` (`Student`, `FacultyMember`, `SecurityOfficer`, `ParkingAdministrator`), guest passes extend `ParkingPermit`, and new violation types add an enum value plus a `PenaltyTable` entry without rewriting controller workflows.
- Lets the team add features or rules with lower risk of breaking existing behavior.

## Liskov Substitution Principle (LSP)
- Subtypes must work anywhere their base type is expected without breaking caller expectations.
- `Student`, `FacultyMember`, `SecurityOfficer`, and `ParkingAdministrator` substitute for `User` (for example in `const User&` controller parameters and test doubles), and `GuestPass` substitutes for `ParkingPermit`.
- Avoids `dynamic_cast` checks and role-specific branches inside controllers.

## Interface Segregation Principle (ISP)
- Modules should depend only on narrow interfaces and small capability checks rather than broad contracts.
- Controllers use the five-method `IRepository<T>` interface, views depend only on their own controller, and enforcement checks narrow capabilities like `canRecordViolations()` instead of inspecting concrete subclasses.
- Prevents unrelated modules from breaking when one slice's internal details change.

## Dependency Inversion Principle (DIP)
- High-level policy should depend on abstractions rather than concrete storage or UI implementations.
- Controllers receive `IRepository<T>&` references in their constructors, so tests inject `InMemoryRepository` while `main.cpp` wires `CsvRepository` and `views/` stays isolated from repository code.
- Separates business logic from file formats and makes automated tests fast and deterministic.

## Input safety
Invalid user input cannot crash the program or leak raw errors. Controllers and models return result enums or `bool` statuses instead of throwing on user mistakes, validate IDs, ranges, and dates before storing, `fromCsv` survives damaged lines, `SecurityOfficer::clean` strips CSV-breaking characters, and views re-prompt on bad input.
