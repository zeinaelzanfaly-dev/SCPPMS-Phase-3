#include "doctest.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#include "models/Enums.h"
#include "models/ParkingPermit.h"
#include "repositories/CsvRepository.h"
#include "repositories/InMemoryRepository.h"
#include "util/Csv.h"
#include "util/Date.h"
#include "util/Text.h"

namespace {

ParkingPermit makePermit(int id, const std::string& plate) {
    return ParkingPermit(id, plate, 5, "Semester", "2025-01-10", "2025-05-10", "",
                         PermitStatus::PendingReview, "");
}

// A file in the system temp folder that is removed before and after a test.
struct TempFile {
    std::string path;
    explicit TempFile(const std::string& name)
        : path((std::filesystem::temp_directory_path() / name).string()) {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
    ~TempFile() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
};

void writeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::trunc);
    file << text;
}

}  // namespace

// ---------------------------------------------------------------- repositories

TEST_CASE("Repository: InMemoryRepository add, find, update, remove") {
    InMemoryRepository<ParkingPermit> repo;

    SUBCASE("a new repository is empty and finds nothing") {
        CHECK(repo.getAll().empty());
        CHECK_FALSE(repo.findById("1").has_value());
    }

    SUBCASE("add then find") {
        repo.add(makePermit(1, "AAA111"));
        repo.add(makePermit(2, "BBB222"));
        REQUIRE(repo.getAll().size() == 2);
        REQUIRE(repo.findById("2").has_value());
        CHECK(repo.findById("2")->getPlateNumber() == "BBB222");
        CHECK(repo.getAll()[0].getPermitId() == 1);  // order of adding is kept
    }

    SUBCASE("adding an existing id keeps the first item") {
        repo.add(makePermit(1, "AAA111"));
        repo.add(makePermit(1, "ZZZ999"));
        CHECK(repo.getAll().size() == 1);
        CHECK(repo.findById("1")->getPlateNumber() == "AAA111");
    }

    SUBCASE("update replaces the item with the same id") {
        repo.add(makePermit(1, "AAA111"));
        ParkingPermit changed = makePermit(1, "AAA111");
        changed.approve();
        CHECK(repo.update(changed));
        CHECK(repo.findById("1")->getStatus() == PermitStatus::Active);
    }

    SUBCASE("update and remove of an unknown id return false") {
        repo.add(makePermit(1, "AAA111"));
        CHECK_FALSE(repo.update(makePermit(9, "NOPE")));
        CHECK_FALSE(repo.remove("9"));
        CHECK_FALSE(repo.remove(""));
        CHECK(repo.getAll().size() == 1);
    }

    SUBCASE("remove deletes only that item") {
        repo.add(makePermit(1, "AAA111"));
        repo.add(makePermit(2, "BBB222"));
        CHECK(repo.remove("1"));
        CHECK_FALSE(repo.findById("1").has_value());
        CHECK(repo.getAll().size() == 1);
        CHECK_FALSE(repo.remove("1"));
    }
}

TEST_CASE("Repository: CsvRepository starts empty when the file is missing") {
    TempFile file("scppms_test_missing.csv");
    CsvRepository<ParkingPermit> repo(file.path);
    CHECK(repo.getAll().empty());

    repo.add(makePermit(1, "AAA111"));
    CHECK(std::filesystem::exists(file.path));
}

TEST_CASE("Repository: CsvRepository keeps data after a reload") {
    TempFile file("scppms_test_reload.csv");
    {
        CsvRepository<ParkingPermit> repo(file.path);
        repo.add(makePermit(1, "AAA111"));
        repo.add(makePermit(2, "BBB222"));
        repo.add(makePermit(3, "CCC333"));

        ParkingPermit changed = makePermit(2, "BBB222");
        changed.approve();
        CHECK(repo.update(changed));
        CHECK(repo.remove("3"));
    }
    CsvRepository<ParkingPermit> reloaded(file.path);
    REQUIRE(reloaded.getAll().size() == 2);
    CHECK(reloaded.findById("2")->getStatus() == PermitStatus::Active);
    CHECK_FALSE(reloaded.findById("3").has_value());
}

TEST_CASE("Repository: CsvRepository skips blank and damaged lines") {
    TempFile file("scppms_test_damaged.csv");
    writeFile(file.path,
              "1,AAA111,5,Semester,2025-01-10,2025-05-10,,Active,\n"
              "\n"
              "this is not csv\n"
              "1,2,3\n"
              "x,AAA,5,Semester,2025-01-10,2025-05-10,,Active,\n"
              "   \n"
              "2,BBB222,5,Semester,2025-01-10,2025-05-10,,PendingReview,\n");
    CsvRepository<ParkingPermit> repo(file.path);
    CHECK(repo.getAll().size() == 2);
    CHECK(repo.findById("1").has_value());
    CHECK(repo.findById("2").has_value());
}

TEST_CASE("Repository: CsvRepository never stores an item without an id") {
    TempFile file("scppms_test_noid.csv");
    CsvRepository<ParkingPermit> repo(file.path);
    repo.add(ParkingPermit::fromCsv("garbage"));  // damaged item, id is ""
    CHECK(repo.getAll().empty());
}

TEST_CASE("Repository: CsvRepository survives a file it cannot write") {
    CsvRepository<ParkingPermit> repo("no_such_folder_scppms/permits.csv");
    repo.add(makePermit(1, "AAA111"));  // must not crash
    CHECK(repo.getAll().size() == 1);   // still works in memory
}

// --------------------------------------------------------------------- helpers

TEST_CASE("Helpers: enum names and unknown text") {
    CHECK(permitStatusFromString(enumName(PermitStatus::Suspended)) == PermitStatus::Suspended);
    CHECK(userRoleFromString(enumName(UserRole::Administrator)) == UserRole::Administrator);
    CHECK(fineStatusFromString(enumName(FineStatus::UnderAppeal)) == FineStatus::UnderAppeal);
    CHECK(violationTypeFromString(enumName(ViolationType::Overstay)) == ViolationType::Overstay);
    CHECK(lotStatusFromString(enumName(LotStatus::Closed)) == LotStatus::Closed);

    // unknown or empty text gives the first value and never throws
    CHECK(permitStatusFromString("garbage") == PermitStatus::PendingReview);
    CHECK(permitStatusFromString("") == PermitStatus::PendingReview);
    CHECK(lotStatusFromString("full") == LotStatus::Available);  // case matters
}

TEST_CASE("Helpers: dates") {
    CHECK(isValidDate("2024-02-29"));
    CHECK_FALSE(isValidDate("2023-02-29"));  // not a leap year
    CHECK_FALSE(isValidDate("2023-13-01"));
    CHECK_FALSE(isValidDate("2023-04-31"));
    CHECK_FALSE(isValidDate("2023-1-01"));
    CHECK_FALSE(isValidDate("abcd-ef-gh"));
    CHECK_FALSE(isValidDate("1800-01-01"));
    CHECK_FALSE(isValidDate(""));
    CHECK(isValidDateTime("2025-03-01 23:59"));
    CHECK_FALSE(isValidDateTime("2025-03-01 24:00"));
    CHECK_FALSE(isValidDateTime("2025-03-01 9:00"));
    CHECK_FALSE(isValidDateTime("2025-03-01"));
    CHECK(compareDates("2025-01-01", "2025-01-02") == -1);
    CHECK(compareDates("2025-01-02", "2025-01-01") == 1);
    CHECK(compareDates("2025-01-01", "2025-01-01") == 0);
    CHECK(isDateRangeValid("2025-01-01", "2025-01-01"));
    CHECK_FALSE(isDateRangeValid("2025-02-01", "2025-01-01"));  // wrong order
    CHECK_FALSE(isDateRangeValid("2025-01-01", "nope"));
    CHECK(dateOf("2025-03-01 14:30") == "2025-03-01");
    CHECK(dateOf("nope").empty());
    CHECK(addMonths("2024-01-31", 1) == "2024-02-29");
    CHECK(addMonths("2023-11-15", 4) == "2024-03-15");
    CHECK(addMonths("2025-01-15", -2) == "2024-11-15");
    CHECK(addMonths("bad", 1).empty());
    CHECK(addMonths("2100-12-01", 1).empty());
    CHECK(isValidDate(todayString()));
    CHECK(isValidDateTime(nowString()));
}

TEST_CASE("Helpers: csv and text") {
    CHECK(splitCsvLine("a,b,,").size() == 4);  // empty fields are kept
    CHECK(splitCsvLine("").size() == 1);
    CHECK(splitCsvLine("a,b\r\n")[1] == "b");
    CHECK(joinCsvFields({"a", "", "c"}) == "a,,c");

    int number = 0;
    CHECK(tryParseInt("42", number));
    CHECK(number == 42);
    CHECK(tryParseInt("-7", number));
    CHECK_FALSE(tryParseInt("", number));
    CHECK_FALSE(tryParseInt("-", number));
    CHECK_FALSE(tryParseInt("4x", number));
    CHECK_FALSE(tryParseInt(" 4", number));
    CHECK_FALSE(tryParseInt("99999999999", number));
    CHECK_FALSE(tryParseInt("2147483648", number));

    double amount = 0;
    CHECK(tryParseDouble("12.5", amount));
    CHECK_FALSE(tryParseDouble("", amount));
    CHECK_FALSE(tryParseDouble("abc", amount));
    CHECK_FALSE(tryParseDouble("nan", amount));
    CHECK_FALSE(tryParseDouble("inf", amount));
    CHECK_FALSE(tryParseDouble("1e999", amount));
    CHECK_FALSE(tryParseDouble("1.2.3", amount));

    CHECK(trim("  a b \n") == "a b");
    CHECK(isBlank("  \t"));
    CHECK(isBlank(""));
    CHECK_FALSE(isBlank(" x "));
    CHECK(cleanText("a,b\nc") == "a b c");
    CHECK(isCsvSafe(cleanText(",,x\r\n")));
    CHECK_FALSE(isCsvSafe("a,b"));
    CHECK_FALSE(isCsvSafe("a\nb"));
}
