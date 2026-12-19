# Manual tests

Run `make` then `./scppms` from the project folder. On the first run the demo accounts are created automatically.
Each member fills the **Result** column (Pass / Fail + date) for their own rows.

Demo logins: `student_2025 / Pass@2025`, `faculty_1 / Faculty@1`, `officer_1 / Officer@1`, `admin_1 / Admin@1`

**Test run:** 19 Dec 2026, on a fresh `data/` folder (only `.gitkeep`), built with `make`, tests run in the order of the table (later rows use data created by earlier rows). Gate checks used the date `2026-12-19`.

| ID | Owner | Req. | Steps | Expected | Result |
|---|---|---|---|---|---|
| M-01 | A | FR1 / AT-01 | Login as `student_2025` with `Pass@2025` | Main menu shows "Signed in as: Student Demo (Student)" | Pass (19 Dec 2026) |
| M-02 | A | FR1 | Login with a wrong password | "Invalid login or password" | Pass (19 Dec 2026) |
| M-03 | A | NFR5 | Enter a wrong password 3 times for `admin_1`, then the right one | "Account locked. Try again later" even with the right password | Pass (19 Dec 2026). The 3rd wrong attempt already shows "Account locked"; the right password is then refused with the same message |
| M-04 | A | FR1 | Login as `officer_1`, then as `admin_1` | Both succeed (officer sees Record/Search, admin sees Record/Search/Edit penalty under option 5) | Pass (19 Dec 2026). Officer: Record, Search. Admin: Record, Search, Edit penalty |
| M-05 | A | FR2 / AT-02 | Student: 1 Register Vehicle, plate `234abc`, type `sedan`, colour `red`, model `fiat` | "Vehicle registered successfully"; option 2 lists it with type `Sedan` | Pass (19 Dec 2026). Listed as `Plate: 234abc \| Type: Sedan \| Color: red \| Model: fiat` (see note 3) |
| M-06 | A | FR2 | Register `234ABC` again | Rejected as a duplicate plate (case does not matter) | Pass (19 Dec 2026). "a vehicle with this plate is already registered" |
| M-07 | A | FR2 | Register a second (`567xyz`) and then a third vehicle (`890def`) | Third is refused: maximum vehicle limit (2) | Pass (19 Dec 2026). Second accepted; third: "maximum vehicle limit (2) reached" |
| M-08 | A | FR2 | Register with an empty plate | "required fields are missing or invalid" | Pass (19 Dec 2026) |
| M-09 | B | FR3 / AT-03 | Student: 3 Permits, Apply, plate `234ABC`, Semester | "Application submitted successfully"; "My permits" shows PendingReview | Pass (19 Dec 2026). Permit 1, `234abc`, Semester, PendingReview, expires 2027-04-19 |
| M-10 | B | FR3 | Apply again for the same vehicle | "already has a permit that is pending or active" | Pass (19 Dec 2026) |
| M-11 | B | FR3 | Apply for a plate that is not yours (a vehicle registered by `faculty_1`), and for a plate nobody registered | Refused: registered to another user / unknown | Pass (19 Dec 2026). "That vehicle is registered to another user." and "No registered vehicle has that plate." |
| M-12 | B | FR4 / AT-04 | Admin: 3 Permits, 3 Review, approve the pending permit | Status becomes Active | Pass (19 Dec 2026). "Permit approved."; the student sees Active |
| M-13 | B | FR4 | Reject a second pending permit with no reason, then with a reason | Empty reason refused; with a reason the permit is Rejected and the reason shows | Pass (19 Dec 2026). Empty reason: "This cannot be empty". With the reason "Not eligible under university rules" the student sees Rejected and the reason |
| M-14 | B | FR4 | Student opens the Permits menu | No "Review pending permits" option | Pass (19 Dec 2026). Only "Apply for a permit", "My permits" and "Back" |
| M-15 | C | FR5 / AT-05 | Main menu 2 (before login) or 4 > 1 | LotA 10, LotB 1, LotC 20 available | Pass (19 Dec 2026) |
| M-16 | C | FR5 | Admin: 4 > 3, LotB, "Vehicle Entered" | LotB shows `Full` | Pass (19 Dec 2026). LotB: Available: Full |
| M-17 | C | FR5 | Admin: 4 > 4, LotA, count 12 | LotA shows 12; LotA is not Full | Pass (19 Dec 2026) |
| M-18 | C | FR6 / AT-06 | 4 > 2, plate `234abc`, LotA, today's date, after M-12 | APPROVED (lot count drops by 1) | Pass (19 Dec 2026). "APPROVED: Gate barrier opening."; LotA went from 12 to 11 |
| M-19 | C | FR6 | Gate check for plate `zzz999` (no permit) on LotA | DENIED: no valid permit or guest pass (a "wrong lot" denial is covered by the automated AT-06 test, because approved permits are valid in every lot) | Pass (19 Dec 2026) |
| M-20 | C | FR6 | Admin closes LotA (4 > 5), then a gate check on LotA | DENIED: lot closed | Pass (19 Dec 2026). "Lot closed successfully", then "DENIED: lot closed" |
| M-21 | D | FR7 / AT-07 | Officer: 5 > 1, plate `234ABC`, type, location, `2026-12-17 10:30` | "Violation recorded. Fine #n: 200.00 EGP." | Pass (19 Dec 2026). "Violation recorded. Fine #1: 200.00 EGP." |
| M-22 | D | FR7 | Record with an unregistered plate | "No registered vehicle has that plate" | Pass (19 Dec 2026) |
| M-23 | D | FR7 | Record with date `2026-02-31` | Rejected as invalid date and time | Pass (19 Dec 2026). "Invalid date and time" shown 3 times, then back to the menu; nothing was saved |
| M-24 | D | FR7 | 5 > 2 with every prompt left blank; then plate `234ABC` with dates `2026-12-17` to `2026-12-17`; then the same plate with `2026-12-18` to `2026-12-18` | Blank lists all; the first range shows the violation; the second shows "No violations found" | Pass (19 Dec 2026) |
| M-25 | D | FR8 / AT-08 | Admin: 5 > 3, Expired permit, amount `250`; then, in the same session, 5 > 1 and record an Expired permit violation | "Penalty updated."; the new fine is 250.00 EGP | Pass (19 Dec 2026). Fine #3 was 250.00 EGP. The new amount is not kept after the program closes (see note 1) |
| M-26 | D | FR8 | Student: 5 > 1 My fines, after closing and restarting the program | The fine is still listed (saved in `data/fines.csv`) | Pass (19 Dec 2026). Fines 1 and 2 listed after the restart |
| M-27 | D | NFR5 | Student opens option 5 | Only "My fines" is offered (no Record, Search or Edit penalty) | Pass (19 Dec 2026) |

## Notes

1. **Penalty edits are not saved to disk.** The penalty table is held in memory only, so an amount changed in M-25 goes back to the default (200.00 EGP for Expired permit) the next time the program starts. AT-08 only requires that later fines in the same run use the new amount, which passes. Saving the table to a CSV file would be a separate improvement.
2. All 27 rows were run against the application itself, not only the unit tests. The 67 automated test cases (`make test`) also pass.
3. Vehicle types are stored with a capital first letter and the rest in lower case, so `SUV` is shown as `Suv`.
