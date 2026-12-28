// Game Results & Leaderboard
// Saves your game results with a timestamp. 
// Manages the leaderboard keeping track of the top 10 scores and handles saving/loading the rankings.

#include "Mendoza-Justin-Tetris-State.hpp"
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace tetris {
namespace {

constexpr const char* DATE_FORMAT = "%Y-%m-%d";
constexpr std::size_t DATE_BUFFER_SIZE = 16;

bool validInitials(const std::string& initials) {
  return initials.size() == 3 &&
         std::all_of(initials.begin(), initials.end(), [](char ch) {
           return ch >= 'A' && ch <= 'Z';
         });
}

void normalizeLeaderboard(std::vector<HighScore>& leaderboard) {
  std::stable_sort(leaderboard.begin(), leaderboard.end(),
                   [](const HighScore& lhs, const HighScore& rhs) {
                     return lhs.score > rhs.score;
                   });
  if (leaderboard.size() > LEADERBOARD_CAPACITY) {
    leaderboard.resize(LEADERBOARD_CAPACITY);
  }
}

}

void writeResultsFile(const Game& game, const Config& config,
                      const std::string& filename,
                      std::chrono::steady_clock::duration elapsed) {
  if (filename.empty()) {
    throw std::invalid_argument("Results filename must not be empty");
  }

  std::ofstream out(filename);
  if (!out) {
    throw std::runtime_error("Failed to open output stream for writing: " + filename);
  }

  const auto elapsedSeconds = std::chrono::duration_cast<std::chrono::seconds>(elapsed);

  const std::time_t now = std::time(nullptr);
  std::tm local{};
#ifdef _WIN32
  localtime_s(&local, &now);
#else
  localtime_r(&now, &local);
#endif
  std::string dateBuf(DATE_BUFFER_SIZE, '\0');
  dateBuf.resize(std::strftime(dateBuf.data(), dateBuf.size(), DATE_FORMAT, &local));

  out << GAME_NAME << " Results\n"
      << "Date: " << dateBuf << '\n'
      << "Score: " << game.score() << '\n'
      << "Levels Completed: " << (game.level() - config.startingLevel) << '\n'
      << "Lines Cleared: " << game.lines() << '\n'
      << "Time Elapsed: " << elapsedSeconds.count() << " seconds\n";
  if (!out) {
    throw std::runtime_error("Failed while writing results file: " + filename);
  }
}

std::vector<HighScore> loadLeaderboard(const std::string& filename,
                                       std::string& notes) {
  if (filename.empty()) {
    throw std::invalid_argument("Leaderboard filename must not be empty");
  }

  std::ifstream input(filename);
  if (!input) {
    if (!std::filesystem::exists(filename)) return {};
    throw std::runtime_error("Failed to open leaderboard file: " + filename);
  }

  std::vector<HighScore> leaderboard;
  std::string line;
  std::size_t lineNumber = 0;
  while (std::getline(input, line)) {
    ++lineNumber;
    if (line.empty() || line.front() == '#') continue;

    std::istringstream row(line);
    HighScore entry;
    std::string extra;
    if (!(row >> entry.initials >> entry.score) || (row >> extra) ||
        !validInitials(entry.initials) || entry.score < 0) {
      notes += "[Leaderboard] Line " + std::to_string(lineNumber) +
               ": Invalid entry ignored.\n";
      continue;
    }
    leaderboard.push_back(std::move(entry));
  }
  if (!input.eof()) {
    throw std::runtime_error("Failed while reading leaderboard file: " + filename);
  }

  normalizeLeaderboard(leaderboard);
  return leaderboard;
}

bool addHighScore(std::vector<HighScore>& leaderboard, HighScore entry) {
  if (!validInitials(entry.initials) || entry.score < 0) {
    throw std::invalid_argument("Invalid leaderboard entry");
  }

  normalizeLeaderboard(leaderboard);
  const auto position = std::find_if(
      leaderboard.begin(), leaderboard.end(),
      [&](const HighScore& current) { return current.score < entry.score; });
  const std::size_t rank = static_cast<std::size_t>(
      std::distance(leaderboard.begin(), position));
  if (rank >= LEADERBOARD_CAPACITY) return false;

  leaderboard.insert(position, std::move(entry));
  if (leaderboard.size() > LEADERBOARD_CAPACITY) {
    leaderboard.pop_back();
  }
  return true;
}

void saveLeaderboard(const std::vector<HighScore>& leaderboard,
                     const std::string& filename) {
  if (filename.empty()) {
    throw std::invalid_argument("Leaderboard filename must not be empty");
  }
  const std::size_t count = std::min(leaderboard.size(), LEADERBOARD_CAPACITY);
  for (std::size_t i = 0; i < count; ++i) {
    const HighScore& entry = leaderboard[i];
    if (!validInitials(entry.initials) || entry.score < 0) {
      throw std::invalid_argument("Invalid leaderboard entry");
    }
  }

  std::ofstream output(filename, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("Failed to open leaderboard file for writing: " +
                             filename);
  }
  output << "# initials score\n";
  for (std::size_t i = 0; i < count; ++i) {
    const HighScore& entry = leaderboard[i];
    output << entry.initials << ' ' << entry.score << '\n';
  }
  if (!output) {
    throw std::runtime_error("Failed while writing leaderboard file: " + filename);
  }
}

}
