#ifndef DATE_H
#define DATE_H

#include <cstddef>
#include <cstdio>
#include <ctime>
#include <string>

// Date helpers. Dates are plain strings:
//   date      "YYYY-MM-DD"
//   dateTime  "YYYY-MM-DD HH:MM"
// Nothing here throws. Bad text gives false or an empty string "".

namespace date_detail {

inline constexpr int MIN_YEAR = 1900;
inline constexpr int MAX_YEAR = 2100;

// Reads `count` characters from `start` as a number. false if any is not a digit.
inline bool readDigits(const std::string& text, std::size_t start,
                       std::size_t count, int& out) {
    if (start + count > text.size()) {
        return false;
    }
    int value = 0;
    for (std::size_t i = start; i < start + count; ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        value = value * 10 + (text[i] - '0');
    }
    out = value;
    return true;
}

// Splits "YYYY-MM-DD" into numbers. Checks the shape only, not the calendar.
inline bool splitDate(const std::string& text, int& year, int& month, int& day) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    return readDigits(text, 0, 4, year) &&
           readDigits(text, 5, 2, month) &&
           readDigits(text, 8, 2, day);
}

}  // namespace date_detail

inline bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Number of days in a month (month 1..12). Returns 0 for a bad month.
inline int daysInMonth(int year, int month) {
    static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return DAYS[month - 1];
}

// True only for a real calendar date written exactly as "YYYY-MM-DD".
inline bool isValidDate(const std::string& text) {
    int year = 0, month = 0, day = 0;
    if (!date_detail::splitDate(text, year, month, day)) {
        return false;
    }
    if (year < date_detail::MIN_YEAR || year > date_detail::MAX_YEAR) {
        return false;
    }
    return day >= 1 && day <= daysInMonth(year, month);
}

// True only for "YYYY-MM-DD HH:MM" with a real date and a real time.
inline bool isValidDateTime(const std::string& text) {
    if (text.size() != 16 || text[10] != ' ' || text[13] != ':') {
        return false;
    }
    if (!isValidDate(text.substr(0, 10))) {
        return false;
    }
    int hour = 0, minute = 0;
    if (!date_detail::readDigits(text, 11, 2, hour) ||
        !date_detail::readDigits(text, 14, 2, minute)) {
        return false;
    }
    return hour <= 23 && minute <= 59;
}

// -1 if a is earlier than b, 0 if equal, 1 if later.
// Only meaningful when both are valid dates (check with isValidDate first).
inline int compareDates(const std::string& a, const std::string& b) {
    int result = a.compare(b);
    if (result < 0) return -1;
    if (result > 0) return 1;
    return 0;
}

// True when both dates are valid and `from` is not after `to`.
// Handy for "search between two dates" screens.
inline bool isDateRangeValid(const std::string& from, const std::string& to) {
    return isValidDate(from) && isValidDate(to) && compareDates(from, to) <= 0;
}

// The date part of a dateTime ("2025-03-01 14:30" -> "2025-03-01").
// A plain valid date is returned as it is. Anything else gives "".
inline std::string dateOf(const std::string& text) {
    if (isValidDateTime(text)) {
        return text.substr(0, 10);
    }
    if (isValidDate(text)) {
        return text;
    }
    return "";
}

// Adds (or subtracts, if negative) whole months to a date. If the target month
// is shorter, the day is moved back to its last day, e.g. 2024-01-31 + 1 month
// = 2024-02-29. Returns "" for an invalid date or an out-of-range result.
inline std::string addMonths(const std::string& date, int months) {
    if (!isValidDate(date) || months < -1200 || months > 1200) {
        return "";
    }
    int year = 0, month = 0, day = 0;
    date_detail::splitDate(date, year, month, day);

    int totalMonths = year * 12 + (month - 1) + months;
    int newYear = totalMonths / 12;
    int newMonth = totalMonths % 12 + 1;
    if (newYear < date_detail::MIN_YEAR || newYear > date_detail::MAX_YEAR) {
        return "";
    }
    int lastDay = daysInMonth(newYear, newMonth);
    if (day > lastDay) {
        day = lastDay;
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", newYear, newMonth, day);
    return buffer;
}

namespace date_detail {

// Formats the current local time with a strftime pattern.
inline std::string formatNow(const char* pattern) {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), pattern, &local);
    return buffer;
}

}  // namespace date_detail

// Today's date as "YYYY-MM-DD".
inline std::string todayString() {
    return date_detail::formatNow("%Y-%m-%d");
}

// Current date and time as "YYYY-MM-DD HH:MM".
inline std::string nowString() {
    return date_detail::formatNow("%Y-%m-%d %H:%M");
}

#endif
