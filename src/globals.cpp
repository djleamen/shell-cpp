/**
 * @file globals.cpp
 * @brief Definitions of global variables shared across modules.
 */
#include "globals.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cctype>
#include <string_view>
#include <charconv>

int& last_appended_index() {
  static int val = -1;
  return val;
}

std::map<std::string, std::string, std::less<>>& completion_registry() {
  static std::map<std::string, std::string, std::less<>> val;
  return val;
}

std::vector<BackgroundJob>& bg_jobs() {
  static std::vector<BackgroundJob> val;
  return val;
}

std::map<std::string, std::string, std::less<>>& shell_variables() {
  static std::map<std::string, std::string, std::less<>> val;
  return val;
}

std::string lookupVariable(std::string_view name) {
  if (auto it = shell_variables().find(name); it != shell_variables().end())
    return it->second;
  const char* env = std::getenv(std::string(name).c_str());
  return env ? env : "";
}

const std::array<const char*, 10> builtin_commands = {
  "echo",
  "exit",
  "type",
  "pwd",
  "cd",
  "history",
  "jobs",
  "complete",
  "declare",
  nullptr
};

bool parseNumericArg(const std::string& arg, int& out) {
  const char* first = arg.c_str();
  const char* last = first + arg.size();
  if (first != last && *first == '+') ++first;
  int value = 0;
  auto [ptr, ec] = std::from_chars(first, last, value);
  if (ec != std::errc() || ptr != last || first == last) return false;
  out = value;
  return true;
}
