#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include <string>

namespace console {
void line(const std::string& text = "");
void header(const std::string& title);
std::string prompt(const std::string& label);

// Like prompt(), but an empty answer is accepted and returned as "". Use it for fields that
// say "blank = any" or "blank = cancel". Commas and line breaks are still refused.
std::string promptOptional(const std::string& label);
int promptInt(const std::string& label, int minValue, int maxValue);
}  // namespace console

#endif
