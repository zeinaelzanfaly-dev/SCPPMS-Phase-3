#include "User.h"
#include "util/Hash.h"
#include <ctime>
#include <string>
#include <iomanip>
#include <sstream>
using namespace std;

//constructor
User::User(int userId,
           const string& name,
           const string& email,
           const string& passwordHash,
           int failedAttempts,
           bool isLocked,
           const string& lockedUntil)
    : userId_(userId),
      name_(name),
      email_(email),
      passwordHash_(passwordHash),
      failedAttempts_(failedAttempts),
      isLocked_(isLocked),
      lockedUntil_(lockedUntil),
      isLoggedIn_(false) {}

// Non-pure virtual defaults (no "virtual" keyword here)
bool User::canReviewPermits() const { return false; }
bool User::canRecordViolations() const { return false; }

// Getters
bool User::isLoggedIn() const { return isLoggedIn_; }
bool User::isLocked() const { return isLocked_; }
int User::getUserId() const { return userId_; }
int User::getFailedAttempts() const { return failedAttempts_; }
string User::getName() const { return name_; }
string User::getEmail() const { return email_; }
string User::getPasswordHash() const { return passwordHash_; }
string User::getId() const { return to_string(userId_); }

//login: Checks if the account is locked (unlocking it if the timer expired), verifies the password, and either logs the user in or counts a failed attempt—locking the account after 3 wrong tries.
bool User::login(const string& password, const string& dateTime)
{
    if(isLocked_)
    {
        if(dateTime<lockedUntil_){return false;}
        else {unlockAccount();}
    }
    if(hashPassword(password)==passwordHash_)
    {
        failedAttempts_=0;
        isLoggedIn_=true;
        return true;
    }
    else
    {
        failedAttempts_+=1;
        if(failedAttempts_>=MAX_FAILED_ATTEMPTS)
        {
            lockAccount(addMinutes(dateTime,LOCK_MINUTES));
            return false;
        }
        return false;
    }
}

//logout: logs user out by setting isLoggedIn_ to false
void User::logout()
{
    isLoggedIn_=false;
}

//lockAccount: locks user account until a given date (YYYY-MM-DD HH:MM)
void User::lockAccount(const string& until)
{
    isLocked_=true;
    lockedUntil_=until;
    isLoggedIn_=false;
}

//unlockAccount: unlocks user account
void User::unlockAccount()
{
    isLocked_=false;
    failedAttempts_=0;
    lockedUntil_="";
}

//toCsv: outputs user info in a string format seperated by a comma
string User::toCsv()const
{
    return to_string(userId_) + "," +
           roleToString(getRole()) + "," +
           name_ + "," +
           email_ + "," +
           passwordHash_ + "," +
           to_string(failedAttempts_) + "," +
           (isLocked_ ? "1" : "0") + "," +
           lockedUntil_ + "," +
           extraFields();
}

//addMinutes:
string User::addMinutes(const string& dateTime, int minutes)
{
    tm t{}; //creates a calender-time structures with fields(year/month/etc..)+ initializes all fields to zero
    istringstream in(dateTime); //allows reading date with >>
    in >> get_time(&t, "%y-%m-%d %H:%M"); //reads string using exact pattern YYYY-MM-DD HH:MM
    if (in.fail()){return dateTime;} //if dateTime didn't match format it returns it unchanged
    t.tm_min += minutes; //add minutes exactly to minutes field
    t.tm_isdst = -1; // regarding daylight savings
    mktime(&t);

    //formats the result back into a string
    ostringstream out;
    out << put_time(&t, "%Y-%m-%d %H:%M");
    return out.str();
}
