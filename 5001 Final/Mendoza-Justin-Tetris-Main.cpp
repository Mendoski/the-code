// Tetris Game - Main Entry Point
// This is where everything runs featuring the game loop, handling input, updating
// the game state, and drawing to the screen. Runs at 60 FPS and ties together all the other game systems.

#include "Mendoza-Justin-Tetris-UI.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/screen/terminal.hpp>
#include <chrono>
#include <deque>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

constexpr const char* CONFIG_FILE = "Mendoza-Justin-Tetris-Config.txt";
constexpr const char* RESULTS_FILE = "Tetris-Results.txt";
constexpr const char* LEADERBOARD_FILE = "Tetris-Leaderboard.txt";
constexpr int FRAMES_PER_SECOND = 60;
constexpr auto FRAME_TIME = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
    std::chrono::duration<double>{1.0 / FRAMES_PER_SECOND});

std::string findConfigPath() {
  if (std::filesystem::exists(CONFIG_FILE)) return CONFIG_FILE;
#ifdef TETRIS_SOURCE_DIR
  const std::filesystem::path alt = std::filesystem::path(TETRIS_SOURCE_DIR) / CONFIG_FILE;
  if (std::filesystem::exists(alt)) return alt.string();
#endif
  return CONFIG_FILE;
}

}

int main() {
  using namespace tetris;

  Config config;
  std::string notes;
  try {
    loadConfiguration(config, findConfigPath(), notes);
  } catch (const std::exception& e) {
    notes += "[Fatal] Error reading config file: " + std::string(e.what()) + ". Using engine defaults.\n";
  }

  std::vector<HighScore> leaderboard;
  try {
    leaderboard = loadLeaderboard(LEADERBOARD_FILE, notes);
  } catch (const std::exception& e) {
    notes += "[Leaderboard] " + std::string(e.what()) + '\n';
  }

  auto screen = ftxui::ScreenInteractive::Fullscreen();
  tetris::Game game(config);
  std::deque<Action> pending;
  std::string initials;
  std::string leaderboardMessage;
  bool scoreSubmitted = false;
  const auto submitScore = [&] {
    if (scoreSubmitted || initials.size() != 3) return;
    auto updatedLeaderboard = leaderboard;
    const bool ranked = addHighScore(
        updatedLeaderboard, HighScore{initials, game.score()});
    if (!ranked) {
      scoreSubmitted = true;
      leaderboardMessage = "Score did not make the top 10.";
      return;
    }
    try {
      saveLeaderboard(updatedLeaderboard, LEADERBOARD_FILE);
      leaderboard = updatedLeaderboard;
      scoreSubmitted = true;
      leaderboardMessage = "Score saved.";
    } catch (const std::exception& e) {
      leaderboardMessage = "[Leaderboard] Save failed: " + std::string(e.what());
    }
  };
  const auto currentLayout = [&] {
    return renderGame(game, notes, leaderboard, initials, scoreSubmitted,
                      leaderboardMessage);
  };
  const auto terminalIsTooSmall = [&] {
    return !terminalFits(ftxui::Terminal::Size(), gameLayoutSize(currentLayout()));
  };
  bool wasTooSmall = terminalIsTooSmall();

  auto renderer = ftxui::Renderer([&] {
    auto layout = currentLayout();
    const auto required = gameLayoutSize(layout);
    if (!terminalFits(ftxui::Terminal::Size(), required)) {
      return renderTerminalTooSmall(required);
    }
    return layout;
  });
  auto root = ftxui::CatchEvent(renderer, [&](const ftxui::Event& event) {
    const auto action = keyToAction(event);
    if (terminalIsTooSmall()) {
      if (action && *action == Action::Quit) {
        pending.push_back(*action);
        return true;
      }
      return isKeyboardEvent(event);
    }
    if (game.isOver()) {
      if (event == ftxui::Event::Escape) {
        screen.Exit();
        return true;
      }
      if (!scoreSubmitted) {
        if (event == ftxui::Event::Return) {
          if (initials.size() == 3) {
            submitScore();
          } else {
            leaderboardMessage = "Enter three letters first.";
          }
          return true;
        }
        if (event == ftxui::Event::Backspace) {
          if (!initials.empty()) initials.pop_back();
          return true;
        }
        if (event.is_character()) {
          const std::string character = event.character();
          if (character.size() == 1 && initials.size() < 3) {
            char initial = character[0];
            if (initial >= 'a' && initial <= 'z') {
              initial = static_cast<char>(initial - 'a' + 'A');
            }
            if (initial >= 'A' && initial <= 'Z') initials.push_back(initial);
            leaderboardMessage.clear();
          }
          return true;
        }
        return isKeyboardEvent(event);
      }
      if (action && *action == Action::Restart) {
        pending.push_back(*action);
        return true;
      }
      if (action && *action == Action::Quit) {
        screen.Exit();
        return true;
      }
      return isKeyboardEvent(event);
    }

    if (!action) return false;
    pending.push_back(*action);
    return true;
  });

  ActivePlayTime playTime;
  auto previous = std::chrono::steady_clock::now();

  ftxui::Loop loop(&screen, root);
  while (!loop.HasQuitted()) {
    const auto frameStart = std::chrono::steady_clock::now();

    loop.RunOnce();
    const bool tooSmall = terminalIsTooSmall();
    playTime.add(frameStart - previous, game, wasTooSmall, tooSmall);
    bool quitRequested = false;
    while (!pending.empty()) {
      const Action action = pending.front();
      pending.pop_front();
      if (action != Action::Quit && terminalIsTooSmall()) continue;
      game.handleAction(action);
      if (action == Action::Restart) {
        playTime.reset();
        initials.clear();
        leaderboardMessage.clear();
        scoreSubmitted = false;
      }
      if (action == Action::Quit) {
        screen.Exit();
        quitRequested = true;
        break;
      }
    }
    if (quitRequested || loop.HasQuitted()) break;
    
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(frameStart - previous);
    const bool tooSmallAfterInput = terminalIsTooSmall();
    if (!tooSmallAfterInput && !wasTooSmall) game.update(elapsed);
    wasTooSmall = tooSmallAfterInput;
    previous = frameStart;
    screen.PostEvent(ftxui::Event::Custom);

    std::this_thread::sleep_until(frameStart + FRAME_TIME);
  }

  try {
    writeResultsFile(game, config, RESULTS_FILE, playTime.elapsed());
  } catch (const std::exception& e) {
    std::cerr << "Warning: Could not save final results file: " << e.what() << '\n';
  }
  return 0;
}
