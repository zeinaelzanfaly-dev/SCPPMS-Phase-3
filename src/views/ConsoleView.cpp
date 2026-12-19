#include "views/ConsoleView.h"

#include <cctype>
#include <iostream>
#include <string>

namespace {

std::string trimWhitespace(const std::string& text) {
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

}  // namespace

namespace console {

void line(const std::string& text) {
    std::cout << text << '\n';
}

void header(const std::string& title) {
    std::cout << "\n=== " << title << " ===\n";
}

std::string prompt(const std::string& label) {
    while (true) {
        std::cout << label << ": ";
        std::string rawInput;
        if (!std::getline(std::cin, rawInput)) {
            return "";
        }
        const std::string input = trimWhitespace(rawInput);
        if (input.empty()) {
            line("Input cannot be empty. Please try again.");
            continue;
        }
        if (input.find(',') != std::string::npos ||
            input.find('\n') != std::string::npos ||
            input.find('\r') != std::string::npos) {
            line("Input cannot contain commas or line breaks. Please try again.");
            continue;
        }
        return input;
    }
}

std::string promptOptional(const std::string& label) {
    while (true) {
        std::cout << label << ": ";
        std::string rawInput;
        if (!std::getline(std::cin, rawInput)) {
            return "";
        }
        const std::string input = trimWhitespace(rawInput);
        if (input.find(',') != std::string::npos) {
            line("Input cannot contain commas. Please try again.");
            continue;
        }
        return input;
    }
}

int promptInt(const std::string& label, int minValue, int maxValue) {
    if (minValue > maxValue) {
        return minValue;
    }
    while (true) {
        std::cout << label << " (" << minValue << "-" << maxValue << "): ";
        std::string rawInput;
        if (!std::getline(std::cin, rawInput)) {
            return minValue;
        }
        const std::string input = trimWhitespace(rawInput);
        if (input.empty()) {
            line("Please enter a valid whole number.");
            continue;
        }
        try {
            std::size_t pos = 0;
            const int value = std::stoi(input, &pos);
            if (pos != input.size()) {
                line("Please enter a valid whole number.");
                continue;
            }
            if (value < minValue || value > maxValue) {
                line("Number out of range. Please try again.");
                continue;
            }
            return value;
        } catch (...) {
            line("Please enter a valid whole number.");
        }
    }
}

}  // namespace console