#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include <string>

namespace console {
void line(const std::string& text = "");
void header(const std::string& title);
std::string prompt(const std::string& label);
int promptInt(const std::string& label, int minValue, int maxValue);
}  // namespace console

#endif
