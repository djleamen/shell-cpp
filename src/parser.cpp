/**
 * @file parser.cpp
 * @brief Implementation of parsePipeline().
 */
#include "parser.h"
#include "globals.h"

#include <cctype>

using namespace std;

static pair<bool, vector<string>> splitByPipe(const string& command) {
  vector<string> segments;
  string current;
  bool in_single = false;
  bool in_double = false;
  bool has_pipe = false;
  size_t i = 0;
  while (i < command.size()) {
    if (char c = command[i]; c == '\\' && !in_single && i + 1 < command.size()) {
      current += c;
      ++i;
      current += command[i];
    } else if (c == '\'' && !in_double) {
      in_single = !in_single;
      current += c;
    } else if (c == '"' && !in_single) {
      in_double = !in_double;
      current += c;
    } else if (c == '|' && !in_single && !in_double) {
      if (!current.empty()) segments.push_back(current);
      current.clear();
      has_pipe = true;
    } else {
      current += c;
    }
    ++i;
  }
  if (!current.empty()) segments.push_back(current);
  return {has_pipe, segments};
}

static void handleBackslash(const string& str, size_t& i, string& current, bool in_double) {
  if (i + 1 >= str.size()) { current += '\\'; return; }
  char next = str[i + 1];
  // Inside double quotes a backslash only escapes the characters that would
  // otherwise be special there: " \ $ and `.
  if (!in_double || next == '"' || next == '\\' || next == '$' || next == '`') {
    ++i; current += str[i];
  } else {
    current += '\\';
  }
}

static bool isNameStart(char c) { return isalpha(static_cast<unsigned char>(c)) || c == '_'; }
static bool isNameChar(char c)  { return isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// Reads the variable reference that starts at str[i] == '$' and returns its
// value through @p value. Advances @p i to the last character of the
// reference. Returns false (leaving @p i alone) when the '$' does not start a
// reference, in which case it is an ordinary character.
static bool readVariable(const string& str, size_t& i, string& value) {
  if (i + 1 >= str.size()) return false;
  if (str[i + 1] == '{') {
    size_t close = str.find('}', i + 2);
    if (close == string::npos) return false;
    value = lookupVariable(str.substr(i + 2, close - i - 2));
    i = close;
    return true;
  }
  if (!isNameStart(str[i + 1])) return false;
  size_t end = i + 1;
  while (end < str.size() && isNameChar(str[end])) ++end;
  value = lookupVariable(str.substr(i + 1, end - i - 1));
  i = end - 1;
  return true;
}

static vector<string> tokenise(const string& cmd_str) {
  vector<string> tokens;
  string current;
  bool in_single = false;
  bool in_double = false;
  // A word that contained quotes is kept even when it ends up empty ("" or
  // "$UNSET"), while an unquoted expansion to nothing produces no word.
  bool quoted = false;
  auto endWord = [&] {
    if (!current.empty() || quoted) tokens.push_back(current);
    current.clear();
    quoted = false;
  };
  size_t i = 0;
  while (i < cmd_str.size()) {
    string value;
    if (char c = cmd_str[i]; c == '\\' && !in_single) {
      handleBackslash(cmd_str, i, current, in_double);
    } else if (c == '\'' && !in_double) {
      in_single = !in_single;
      quoted = true;
    } else if (c == '"' && !in_single) {
      in_double = !in_double;
      quoted = true;
    } else if (c == '$' && !in_single && readVariable(cmd_str, i, value)) {
      if (in_double) {
        current += value;
      } else {
        // Unquoted expansions are split into words on whitespace.
        for (char v : value) {
          if (isspace(static_cast<unsigned char>(v))) endWord();
          else current += v;
        }
      }
    } else if (isspace(static_cast<unsigned char>(c)) && !in_single && !in_double) {
      endWord();
    } else {
      current += c;
    }
    ++i;
  }
  endWord();
  return tokens;
}

static void extractRedirects(vector<string>& args, CommandInfo& info) {
  vector<string> clean;
  size_t i = 0;
  while (i < args.size()) {
    if (const string& tok = args[i]; (tok == ">>" || tok == "1>>") && i + 1 < args.size()) {
      info.has_redirect = true; info.is_append = true;
      ++i;
      info.output_file = args[i];
    } else if ((tok == ">" || tok == "1>") && i + 1 < args.size()) {
      info.has_redirect = true; info.is_append = false;
      ++i;
      info.output_file = args[i];
    } else if (tok == "2>>" && i + 1 < args.size()) {
      info.has_error_redirect = true; info.is_error_append = true;
      ++i;
      info.error_file = args[i];
    } else if (tok == "2>" && i + 1 < args.size()) {
      info.has_error_redirect = true; info.is_error_append = false;
      ++i;
      info.error_file = args[i];
    } else {
      clean.push_back(tok);
    }
    ++i;
  }
  args = move(clean);
}

static CommandInfo parseCommand(const string& cmd_str) {
  CommandInfo info{};
  vector<string> args = tokenise(cmd_str);
  extractRedirects(args, info);
  info.args = move(args);
  return info;
}

PipelineInfo parsePipeline(const string& command) {
  auto [has_pipe, segments] = splitByPipe(command);
  PipelineInfo pipeline;
  pipeline.has_pipe = has_pipe;
  for (const auto& seg : segments)
    pipeline.commands.push_back(parseCommand(seg));
  return pipeline;
}
