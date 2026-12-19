#ifndef TEXT_H
#define TEXT_H

#include <cctype>
#include <cstddef>
#include <string>

// Small helpers for text typed by users. Text that gets saved to a CSV file
// must not contain commas or line breaks (project input safety rule), so:
//   isCsvSafe(text)   -> check it
//   cleanText(text)   -> fix it

// Removes spaces, tabs and line breaks from both ends.
inline std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() &&
           std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

// True if the text is empty or only whitespace.
inline bool isBlank(const std::string& text) {
    return trim(text).empty();
}

// True if the text has no comma and no line break, so it is safe to save.
inline bool isCsvSafe(const std::string& text) {
    return text.find_first_of(",\r\n") == std::string::npos;
}

// Turns commas and line breaks into spaces, then trims the ends.
// The result always passes isCsvSafe.
inline std::string cleanText(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (c == ',' || c == '\r' || c == '\n') {
            c = ' ';
        }
    }
    return trim(result);
}

// Plate comparison helpers: "abc123", " ABC123 " and "Abc123" are the same plate.
// Use samePlate() everywhere two plates are compared (permits, gate, violations).
inline std::string plateKey(const std::string& plate) {
    std::string key = trim(plate);
    for (char& c : key) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return key;
}

inline bool samePlate(const std::string& a, const std::string& b) {
    return plateKey(a) == plateKey(b);
}

#endif
