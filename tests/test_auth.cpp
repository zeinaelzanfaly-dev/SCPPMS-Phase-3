// tests/test_auth.cpp (Member A, AT-01 / FR1 / NFR3 / NFR5): checks login by email or username, unknown user,
// the 3-strike lock and its expiry, SHA-256 hashing and UserRepository save/reload. Uses doctest (Member D).
#include "doctest.h"
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include "controllers/AuthController.h"
#include "models/FacultyMember.h"
#include "models/Student.h"
#include "models/User.h"
#include "repositories/UserRepository.h"
#include "util/Hash.h"
// Helper to create a repository with one student account in memory.
static UserRepository makeRepo() {
    UserRepository repo(""); // empty path = memory-only for tests
    auto student = std::make_unique<Student>(
        1,
        "Student 2025",
        "student_2025@cu.edu.eg",
        hashPassword("Pass@2025"),
        0,
        false,
        "",
        "S2025001",
        false
    );
    repo.add(std::move(student));
    return repo;
}
TEST_CASE("Hash: SHA-256 matches known digest for 'abc'") {
    CHECK(hashPassword("abc") ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}
TEST_CASE("AT-01: Valid login succeeds with full email or username") {
    UserRepository repo = makeRepo();
    AuthController auth(repo);
    User* loggedIn = nullptr;
    // Login with full email
    CHECK(auth.login("student_2025@cu.edu.eg", "Pass@2025", loggedIn) == LoginStatus::Success);
    REQUIRE(loggedIn != nullptr);
    CHECK(loggedIn->isLoggedIn());
    CHECK(loggedIn->getRole() == UserRole::Student);
    CHECK(loggedIn->getFailedAttempts() == 0);
    CHECK_FALSE(loggedIn->canReviewPermits());
    CHECK_FALSE(loggedIn->canRecordViolations());
    auth.logout(*loggedIn);
    CHECK_FALSE(loggedIn->isLoggedIn());
    // Login with username part before '@'
    loggedIn = nullptr;
    CHECK(auth.login("student_2025", "Pass@2025", loggedIn) == LoginStatus::Success);
    REQUIRE(loggedIn != nullptr);
    CHECK(loggedIn->isLoggedIn());
}
TEST_CASE("AT-01: Unknown user returns UnknownUser") {
    UserRepository repo = makeRepo();
    AuthController auth(repo);
    User* loggedIn = nullptr;
    CHECK(auth.login("nobody@cu.edu.eg", "Pass@2025", loggedIn) == LoginStatus::UnknownUser);
    CHECK(loggedIn == nullptr);
}
TEST_CASE("AT-01: Account locks after 3 consecutive wrong passwords and resets on success") {
    UserRepository repo = makeRepo();
    AuthController auth(repo);
    User* loggedIn = nullptr;
    // 2 wrong attempts keep the account open
    CHECK(auth.login("student_2025", "wrong1", loggedIn) == LoginStatus::WrongPassword);
    CHECK(loggedIn == nullptr);
    CHECK(auth.login("student_2025", "wrong2", loggedIn) == LoginStatus::WrongPassword);
    // Correct password while open resets counter to 0
    CHECK(auth.login("student_2025", "Pass@2025", loggedIn) == LoginStatus::Success);
    REQUIRE(loggedIn != nullptr);
    CHECK(loggedIn->getFailedAttempts() == 0);
    auth.logout(*loggedIn);
    // 3 consecutive wrong attempts lock the account on the 3rd try
    CHECK(auth.login("student_2025", "bad1", loggedIn) == LoginStatus::WrongPassword);
    CHECK(auth.login("student_2025", "bad2", loggedIn) == LoginStatus::WrongPassword);
    CHECK(auth.login("student_2025", "bad3", loggedIn) == LoginStatus::AccountLocked);
    CHECK(loggedIn == nullptr);
    // Even the right password is rejected while locked
    CHECK(auth.login("student_2025", "Pass@2025", loggedIn) == LoginStatus::AccountLocked);
    CHECK(loggedIn == nullptr);
}
TEST_CASE("User lock expires at or after lockedUntil") {
    Student s(
        2,
        "Test Student",
        "ts@cu.edu.eg",
        hashPassword("Secret123"),
        0,
        false,
        "",
        "S2025002",
        false
    );
    // Third wrong attempt at 10:02 locks the account until 10:17 (15 minutes later)
    CHECK_FALSE(s.login("wrong", "2026-12-19 10:00"));
    CHECK_FALSE(s.login("wrong", "2026-12-19 10:01"));
    CHECK_FALSE(s.login("wrong", "2026-12-19 10:02"));
    CHECK(s.isLocked());
    // Rejected before 10:17
    CHECK_FALSE(s.login("Secret123", "2026-12-19 10:16"));
    CHECK(s.isLocked());
    // Unlocks automatically at 10:17 and accepts correct password
    CHECK(s.login("Secret123", "2026-12-19 10:17"));
    CHECK_FALSE(s.isLocked());
    CHECK(s.getFailedAttempts() == 0);
    CHECK(s.isLoggedIn());
}
TEST_CASE("User CSV includes role, fields, hash (never plain password), and extraFields") {
    FacultyMember f(
        10,
        "Dr. Ali",
        "ali@cu.edu.eg",
        hashPassword("Fac@2025"),
        1,
        false,
        "",
        "EMP100",
        "CS"
    );
    const std::string csv = f.toCsv();
    CHECK(csv.find("Fac@2025") == std::string::npos);
    CHECK(csv.find(hashPassword("Fac@2025")) != std::string::npos);
    CHECK(csv.find("EMP100") != std::string::npos);
    CHECK(csv.find("CS") != std::string::npos);
}
TEST_CASE("Hash: SHA-256 matches known digests for the empty string and a padding-boundary input") {
    CHECK(hashPassword("") ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(hashPassword("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

TEST_CASE("AT-01: lock expires through AuthController after LOCK_MINUTES") {
    UserRepository repo = makeRepo();
    AuthController auth(repo);
    User* loggedIn = nullptr;

    CHECK(auth.login("student_2025", "bad1", loggedIn, "2026-12-19 10:00") == LoginStatus::WrongPassword);
    CHECK(auth.login("student_2025", "bad2", loggedIn, "2026-12-19 10:01") == LoginStatus::WrongPassword);
    CHECK(auth.login("student_2025", "bad3", loggedIn, "2026-12-19 10:02") == LoginStatus::AccountLocked);

    // Still locked one minute before the lock runs out, even with the right password
    CHECK(auth.login("student_2025", "Pass@2025", loggedIn, "2026-12-19 10:16") == LoginStatus::AccountLocked);
    CHECK(loggedIn == nullptr);

    // Lock is lifted at 10:17
    CHECK(auth.login("student_2025", "Pass@2025", loggedIn, "2026-12-19 10:17") == LoginStatus::Success);
    REQUIRE(loggedIn != nullptr);
    CHECK(loggedIn->getFailedAttempts() == 0);
}

TEST_CASE("User: lock time rolls over midnight and month end, and a bad time still locks") {
    Student s(3, "Night Owl", "no@cu.edu.eg", hashPassword("Secret123"), 0, false, "", "S2025003", false);
    CHECK_FALSE(s.login("x", "2026-12-31 23:50"));
    CHECK_FALSE(s.login("x", "2026-12-31 23:50"));
    CHECK_FALSE(s.login("x", "2026-12-31 23:50"));
    CHECK(s.isLocked());
    CHECK(s.toCsv().find("2027-01-01 00:05") != std::string::npos);

    Student t(4, "Bad Clock", "bc@cu.edu.eg", hashPassword("Secret123"), 0, false, "", "S2025004", false);
    CHECK_FALSE(t.login("x", ""));
    CHECK_FALSE(t.login("x", ""));
    CHECK_FALSE(t.login("x", ""));
    CHECK(t.isLocked()); // fails closed instead of skipping the lock
}

TEST_CASE("UserRepository: rejects duplicate id or login name and unsafe CSV text") {
    UserRepository repo("");
    CHECK(repo.add(std::make_unique<Student>(1, "A", "a@cu.edu.eg", "h", 0, false, "", "S1", false)));
    CHECK_FALSE(repo.add(std::make_unique<Student>(1, "B", "b@cu.edu.eg", "h", 0, false, "", "S2", false)));
    CHECK_FALSE(repo.add(std::make_unique<Student>(2, "C", "a@other.edu", "h", 0, false, "", "S3", false)));
    CHECK_FALSE(repo.add(std::make_unique<Student>(3, "Bad,Name", "d@cu.edu.eg", "h", 0, false, "", "S4", false)));
    CHECK_FALSE(repo.add(std::make_unique<Student>(4, "E", "", "h", 0, false, "", "S5", false)));
    CHECK(repo.count() == 1);
    CHECK(repo.findByLogin("") == nullptr);
}

TEST_CASE("UserRepository: save and reload keeps lock state and unsupported-role lines") {
    const std::string path = "test_users_tmp.csv";
    {
        std::ofstream seed(path);
        seed << "9,Security,Officer One,officer_1@cu.edu.eg,somehash,0,0,,B100,A\n";
    }
    {
        UserRepository repo(path);
        CHECK(repo.add(std::make_unique<Student>(1, "A", "a@cu.edu.eg", hashPassword("x"), 0, false, "", "S1", true)));
        AuthController auth(repo);
        User* u = nullptr;
        auth.login("a", "bad", u, "2026-12-19 10:00");
        auth.login("a", "bad", u, "2026-12-19 10:00");
        CHECK(auth.login("a", "bad", u, "2026-12-19 10:00") == LoginStatus::AccountLocked);
    }
    UserRepository reloaded(path);
    User* a = reloaded.findByLogin("a@cu.edu.eg");
    REQUIRE(a != nullptr);
    CHECK(a->isLocked());
    CHECK(a->getRole() == UserRole::Student);

    std::ifstream in(path);
    std::string all((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(all.find("officer_1@cu.edu.eg") != std::string::npos); // line the repo could not load survives
    in.close();
    std::remove(path.c_str());
}

// --- Fix: every role can be seeded, saved, reloaded and can log in ---
#include "models/ParkingAdministrator.h"
#include "models/SecurityOfficer.h"
#include "SeedData.h"

TEST_CASE("Seed users: all four demo logins work, also after save and reload") {
    const std::string path = "seed_users_test_tmp.csv";
    std::remove(path.c_str());
    {
        UserRepository repo(path);
        seed_data::seedUsers(repo);
        CHECK(repo.count() == 4);
    }
    UserRepository reloaded(path);   // officer and admin lines must be read back, not skipped
    CHECK(reloaded.count() == 4);
    AuthController auth(reloaded);
    struct Demo { const char* login; const char* password; UserRole role; bool review; bool record; };
    const Demo demos[] = {
        {"student_2025", "Pass@2025", UserRole::Student, false, false},
        {"faculty_1", "Faculty@1", UserRole::Faculty, false, false},
        {"officer_1", "Officer@1", UserRole::Security, false, true},
        {"admin_1", "Admin@1", UserRole::Administrator, true, true},
    };
    for (const Demo& d : demos) {
        User* user = nullptr;
        CHECK(auth.login(d.login, d.password, user) == LoginStatus::Success);
        REQUIRE(user != nullptr);
        CHECK(user->getRole() == d.role);
        CHECK(user->canReviewPermits() == d.review);
        CHECK(user->canRecordViolations() == d.record);
    }
    seed_data::seedUsers(reloaded);  // second run must not add duplicates
    CHECK(reloaded.count() == 4);
    std::remove(path.c_str());
}
