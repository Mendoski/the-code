// Config File Parser
// Reads the game config file and loads settings like board size, starting level,
// and scoring parameters. Falls back to defaults if something goes wrong.

#include "Mendoza-Justin-Tetris-State.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace tetris {
namespace {

constexpr int MIN_PLAYABLE_DIM = 4;
constexpr int MAX_PLAYABLE_DIM = 40;
constexpr char ASSIGN_CHAR = '=';

struct IntRule {
  const char* name;
  int Config::*field;
  int min;
  int max;
  const char* invalidReason;
};

constexpr int MAX_INT = std::numeric_limits<int>::max();
constexpr IntRule RULES[] = {
    {"board_width", &Config::boardWidth, MIN_PLAYABLE_DIM, MAX_PLAYABLE_DIM, nullptr},
    {"board_height", &Config::boardHeight, MIN_PLAYABLE_DIM, MAX_PLAYABLE_DIM, nullptr},
    {"starting_level", &Config::startingLevel, 1, MAX_INT, "must be positive"},
    {"score_single", &Config::singleLineScore, 0, MAX_INT, "cannot be negative"},
    {"score_double", &Config::doubleLineScore, 0, MAX_INT, "cannot be negative"},
    {"score_triple", &Config::tripleLineScore, 0, MAX_INT, "cannot be negative"},
    {"score_tetris", &Config::tetrisScore, 0, MAX_INT, "cannot be negative"},
    {"lines_per_level", &Config::linesPerLevel, 1, MAX_INT, "must be positive"},
};

std::string loadTextFileFromDisk(const std::filesystem::path& path) {
  std::ifstream file(path);
  if (!file) {
    if (!std::filesystem::exists(path)) return "";
    throw std::runtime_error("Failed to open file stream for: " + path.string());
  }

  std::string content{std::istreambuf_iterator<char>{file},
                      std::istreambuf_iterator<char>{}};
  if (file.bad()) {
    throw std::runtime_error("Failed while reading file: " + path.string());
  }
  return content;
}

std::string trim(const std::string& value) {
  const std::size_t first = value.find_first_not_of(" \t\r");
  if (first == std::string::npos) return "";
  const std::size_t last = value.find_last_not_of(" \t\r");
  return value.substr(first, last - first + 1);
}

}

void loadConfiguration(Config& config, const std::string& filename,
                       std::string& notes) {
  if (filename.empty()) {
    notes += "[Config] Config filename must not be empty. Using defaults.\n";
    return;
  }

  const std::string content = loadTextFileFromDisk(filename);
  if (content.empty()) {
    notes += "[Config] '" + filename + "' not found or empty. Using defaults.\n";
    return;
  }

  std::stringstream ss(content);
  std::string line;
  int lineNum = 0;
  std::unordered_set<std::string> seenKeys;
  while (std::getline(ss, line)) {
    ++lineNum;
    line = trim(line.substr(0, line.find('#')));
    if (line.empty()) continue;
    const std::size_t eq = line.find(ASSIGN_CHAR);
    if (eq == std::string::npos) {
      notes += "[Config] Line " + std::to_string(lineNum) + ": Skipping line without assignment operator '=': \"" + line + "\"\n";
      continue;
    }

    std::string key = trim(line.substr(0, eq));
    for (char& ch : key) {
      ch = asciiLower(ch);
    }
    const std::string valueStr = trim(line.substr(eq + 1));
    if (!seenKeys.insert(key).second) {
      notes += "[Config] Line " + std::to_string(lineNum) + ": Duplicate key '" + key + "'. Ignoring.\n";
      continue;
    }

    int value = 0;
    try {
      std::size_t idx = 0;
      value = std::stoi(valueStr, &idx);
      if (idx != valueStr.length()) {
        notes += "[Config] Line " + std::to_string(lineNum) + ": Value for '" + key + "' has trailing text: \"" + valueStr + "\". Keeping default.\n";
        continue;
      }
    } catch (const std::exception&) {
      notes += "[Config] Line " + std::to_string(lineNum) + ": Bad value for '" + key + "': \"" + valueStr + "\". Keeping default.\n";
      continue;
    }

    const IntRule* matched = nullptr;
    for (const IntRule& rule : RULES) {
      if (key == rule.name) {
        matched = &rule;
        break;
      }
    }

    if (!matched) {
      notes += "[Config] Line " + std::to_string(lineNum) + ": Unrecognized option property discovered: '" + key + "'\n";
    } else if (value >= matched->min && value <= matched->max) {
      config.*(matched->field) = value;
    } else if (matched->invalidReason) {
      notes += "[Config] Line " + std::to_string(lineNum) + ": '" + key +
               "' value " + matched->invalidReason + ". Keeping default.\n";
    } else {
      notes += "[Config] Line " + std::to_string(lineNum) + ": '" + key +
               "' value " + std::to_string(value) + " out of bounds [" +
               std::to_string(matched->min) + ", " + std::to_string(matched->max) +
               "]. Keeping default.\n";
    }
  }
}

}
