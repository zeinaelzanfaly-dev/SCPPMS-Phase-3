/*UserRepository is the part of the program that stores, searches, and saves all user
accounts (Student, FacultyMember, SecurityOfficer, and ParkingAdministrator).*/

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "models/User.h"

class UserRepository
{
private:
    /*Reads the CSV file at path_ when the repository is constructed, calls parseUser() on
    each line, and fills users_. Lines that parseUser() cannot turn into a user are kept in
    skippedLines_ so save() never deletes them. If the file doesn't exist or path_ is empty,
    it leaves users_ empty.*/
    void load();

    /*Takes one raw line from the CSV file, checks the role column, and constructs the
    matching subclass (Student or FacultyMember for now; SecurityOfficer and
    ParkingAdministrator once their constructors are confirmed). Returns nullptr if the
    line is invalid, malformed, or has a role that is not supported yet.*/
    static std::unique_ptr<User> parseUser(const std::string& line);

    //Stores the path to the CSV file used for loading and saving.
    std::string path_;

    //Holds every loaded or added user account in memory while the program runs, automatically freeing their memory when UserRepository is destroyed.
    std::vector<std::unique_ptr<User>> users_;

    //Holds raw CSV lines that load() could not understand (for example officer or admin accounts not supported yet), so save() writes them back unchanged instead of losing them.
    std::vector<std::string> skippedLines_;

public:
    /*constructor: takes const reference to string with default value "" (if no argument is passed)
    creates a repo. given a file path, it loads users from CSV file */
    explicit UserRepository(const std::string& path = "");

    /*Adds a user (such as a Student or FacultyMember) into the repository so the repository now
    owns and manages it. Returns false if the user is empty, or if the ID or the login name
    (the email part before @) is already taken, or true if added successfully.*/
    bool add(std::unique_ptr<User> user);

    /*Searches the stored users for one with that exact ID number. Returns a pointer to that user
    if found, or nullptr if no match exists.*/
    User* findById(int userId) const;

    /*Searches for a user by their full email or the username part before @. Returns a pointer
    to that user so AuthController can check their password, or nullptr if not found.*/
    User* findByLogin(const std::string& email) const;

    //Tells the caller how many users are currently stored in the repository.
    std::size_t count() const;

    /*Writes all current users (including updated failed-attempt counters and lock states) back to
    the CSV file at path_, followed by any lines that could not be loaded. Returns true if the
    file was written, false if it could not be opened. If path_ is empty ("", memory-only test
    mode), it does nothing and returns true.*/
    bool save() const;
};
