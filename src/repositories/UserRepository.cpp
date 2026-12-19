// repositories/UserRepository.cpp (Member A, FR1): loads/saves users as CSV and builds the right User subclass
// per role. Keeps unreadable lines so no account is lost. Used by AuthController; officer/admin roles
// come from Members D and B (see the commented cases in parseUser).
#include "repositories/UserRepository.h"
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "models/Enums.h"
#include "models/FacultyMember.h"
#include "models/Student.h"
#include "models/SecurityOfficer.h"
#include "models/ParkingAdministrator.h"
namespace {
/*Cuts one line of the CSV file at every comma and returns the pieces as a list,
e.g. "1,Student,Ali" becomes ["1", "Student", "Ali"]. If the line ends with a comma,
the empty last piece is kept so no column is lost. Only used inside this file.*/
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        fields.push_back(item);
    }
    if (!line.empty() && line.back() == ',') {
        fields.push_back("");
    }
    return fields;
}
/*Tries to turn text such as "42" into a whole number. Returns true and stores the
number in 'out' only if the entire text is a valid number. Returns false, and leaves
'out' untouched, if the text is empty, contains letters, or has anything left over
after the digits. Only used inside this file.*/
bool tryParseInt(const std::string& text, int& out) {
    try {
        std::size_t pos = 0;
        int value = std::stoi(text, &pos);
        if (pos != text.size()) {
            return false;
        }
        out = value;
        return true;
    } catch (...) {
        return false;
    }
}
/*Returns the username part of an email, which is everything before the @
("student_2025@uni.edu" gives "student_2025"). If there is no @, the whole text is
returned. Used so two accounts can never share the same login name. Only used inside
this file.*/
std::string loginNameOf(const std::string& email) {
    std::size_t atPos = email.find('@');
    return (atPos == std::string::npos) ? email : email.substr(0, atPos);
}
/*True if the text contains a comma or line break. Such text would break the CSV format
(one user per line, one column per comma), so add() refuses users that contain it.
Only used inside this file.*/
bool hasCsvBreaker(const std::string& text) {
    return text.find_first_of(",\r\n") != std::string::npos;
}
} // namespace
/*Creates the repository. If a file path is given, it immediately loads all saved
users from that CSV file. If no path is given (memory-only test mode), it starts empty.*/
UserRepository::UserRepository(const std::string& path)
    : path_(path) {
    if (!path_.empty()) {
        load();
    }
}
/*Adds a new user and makes the repository the owner of it. Returns false and adds
nothing if the user is empty, or if another stored user already has the same ID or the
same login name (the email part before @, which also covers an identical email).
Returns true when the user was added. Also refuses a user whose name, email or hash contains
a comma or line break, or whose email has an empty login name.*/
bool UserRepository::add(std::unique_ptr<User> user) {
    if (!user) {
        return false;
    }
    if (hasCsvBreaker(user->getName()) || hasCsvBreaker(user->getEmail()) ||
        hasCsvBreaker(user->getPasswordHash()) || loginNameOf(user->getEmail()).empty()) {
        return false;
    }
    if (findById(user->getUserId()) != nullptr) {
        return false;
    }
    const std::string newLoginName = loginNameOf(user->getEmail());
    for (const auto& existing : users_) {
        if (loginNameOf(existing->getEmail()) == newLoginName) {
            return false;
        }
    }
    users_.push_back(std::move(user));
    return true;
}
/*Looks through all stored users for the one with exactly this ID number. Returns
that user, or nullptr if nobody has that ID.*/
User* UserRepository::findById(int userId) const {
    for (const auto& user : users_) {
        if (user->getUserId() == userId) {
            return user.get();
        }
    }
    return nullptr;
}
/*Looks for a user by what they typed at login: either the full email
("student_2025@uni.edu") or just the part before the @ ("student_2025").
Returns the matching user so the login code can check their password, or nullptr
if nobody matches.*/
User* UserRepository::findByLogin(const std::string& email) const {
    if (email.empty()) {
        return nullptr;
    }
    for (const auto& user : users_) {
        if (user->getEmail() == email || loginNameOf(user->getEmail()) == email) {
            return user.get();
        }
    }
    return nullptr;
}
/*Returns how many users are currently stored in the repository.*/
std::size_t UserRepository::count() const {
    return users_.size();
}
/*Writes every current user, one per line, to the CSV file, so changes such as
failed-login counters and locked accounts are kept for the next run. Lines that could
not be loaded earlier are written back unchanged, so no account is ever lost. Returns
true if the file was written (or there is no file path, which is memory-only test
mode), and false if the file could not be opened.*/
bool UserRepository::save() const {
    if (path_.empty()) {
        return true;
    }
    std::ofstream out(path_);
    if (!out.is_open()) {
        return false;
    }
    for (const auto& user : users_) {
        out << user->toCsv() << '\n';
    }
    for (const auto& line : skippedLines_) {
        out << line << '\n';
    }
    return out.good();
}
/*Reads the CSV file line by line and adds each valid line to the repository as a
user. Blank lines are ignored. A line that cannot be turned into a user (bad format,
duplicate, or a role not supported yet) is remembered as-is so that save() keeps it.
If the file does not exist or there is no file path, the repository stays empty.*/
void UserRepository::load() {
    if (path_.empty()) {
        return;
    }
    std::ifstream in(path_);
    if (!in.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        std::unique_ptr<User> user = parseUser(line);
        if (!user || !add(std::move(user))) {
            skippedLines_.push_back(line);
        }
    }
}
/*Turns one CSV line into a real user object. It reads the role column and builds the
matching class (Student, FacultyMember, SecurityOfficer or ParkingAdministrator). The columns must be in this order:
userId, role, name, email, passwordHash, failedAttempts, isLocked, lockedUntil, then
the role-specific columns (two for Student, FacultyMember and SecurityOfficer, none for
ParkingAdministrator). Returns nullptr if the line has too few columns or a bad number.*/
std::unique_ptr<User> UserRepository::parseUser(const std::string& line) {
    std::vector<std::string> fields = splitCsv(line);
    if (fields.size() < 8) {
        return nullptr;
    }
    int userId = 0;
    int failedAttempts = 0;
    if (!tryParseInt(fields[0], userId) || !tryParseInt(fields[5], failedAttempts)) {
        return nullptr;
    }
    UserRole role = userRoleFromString(fields[1]);
    // userRoleFromString may fall back to a default value for text it does not know; only
    // accept the line if the role text really is that role's name.
    if (enumName(role) != fields[1]) {
        return nullptr;
    }
    const std::string& name = fields[2];
    const std::string& email = fields[3];
    const std::string& passwordHash = fields[4];
    bool isLocked = (fields[6] == "1");
    const std::string& lockedUntil = fields[7];
    switch (role) {
        case UserRole::Student: {
            if (fields.size() < 10) {
                return nullptr;
            }
            bool hasDisability = (fields[9] == "1");
            return std::make_unique<Student>(
                userId, name, email, passwordHash,
                failedAttempts, isLocked, lockedUntil,
                fields[8], hasDisability);
        }
        case UserRole::Faculty: {
            if (fields.size() < 10) {
                return nullptr;
            }
            return std::make_unique<FacultyMember>(
                userId, name, email, passwordHash,
                failedAttempts, isLocked, lockedUntil,
                fields[8], fields[9]);
        }
        case UserRole::Security: {
            if (fields.size() < 10) {
                return nullptr;
            }
            return std::make_unique<SecurityOfficer>(
                userId, name, email, passwordHash,
                fields[8], fields[9],
                failedAttempts, isLocked, lockedUntil);
        }
        case UserRole::Administrator:
            return std::make_unique<ParkingAdministrator>(
                userId, name, email, passwordHash,
                failedAttempts, isLocked, lockedUntil);
        default:
            return nullptr;
    }
}
