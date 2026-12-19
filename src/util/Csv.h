#ifndef CSV_H
#define CSV_H

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

// Helpers for reading and writing one CSV line. Rules of the project:
// no commas inside values, field order = constructor parameter order.
// Nothing here throws: bad text gives false, never an exception.

// Splits one line at every comma. Empty fields are kept, including a last
// empty one ("a,b," gives 3 fields). A trailing \r or \n is dropped.
inline std::vector<std::string> splitCsvLine(const std::string& line) {
    std::string text = line;
    while (!text.empty() && (text.back() == '\r' || text.back() == '\n')) {
        text.pop_back();
    }
    std::vector<std::string> fields;
    std::string current;
    for (char c : text) {
        if (c == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(current);
    return fields;
}

// Joins fields with commas (the opposite of splitCsvLine).
inline std::string joinCsvFields(const std::vector<std::string>& fields) {
    std::string line;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            line += ',';
        }
        line += fields[i];
    }
    return line;
}

// Safe replacement for std::stoi. Accepts an optional leading '-' and digits
// only. Returns false (and leaves `out` alone) for empty text, letters,
// spaces, or numbers that do not fit in an int.
inline bool tryParseInt(const std::string& text, int& out) {
    if (text.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool negative = false;
    if (text[0] == '-') {
        negative = true;
        i = 1;
    }
    if (i >= text.size()) {
        return false;
    }
    long long value = 0;
    for (; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        value = value * 10 + (text[i] - '0');
        if (value > 2147483648LL) {
            return false;  // too big, stop before it can overflow
        }
    }
    if (negative) {
        value = -value;
    }
    if (value < std::numeric_limits<int>::min() ||
        value > std::numeric_limits<int>::max()) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

// Safe replacement for std::stod. Rejects empty text, letters (so "nan" and
// "inf" too), several dots, and values that overflow.
inline bool tryParseDouble(const std::string& text, double& out) {
    if (text.empty()) {
        return false;
    }
    for (char c : text) {
        bool allowed = (c >= '0' && c <= '9') || c == '.' || c == '-' ||
                       c == '+' || c == 'e' || c == 'E';
        if (!allowed) {
            return false;
        }
    }
    const char* begin = text.c_str();
    char* end = nullptr;
    errno = 0;
    double value = std::strtod(begin, &end);
    if (end != begin + text.size() || errno == ERANGE) {
        return false;
    }
    if (!std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

#endif
