// UI Interface
// Declares functions for drawing the game to the terminal and handling keyboard input. 
// Uses the ftxui library to render everything nicely in the terminal.

#pragma once

#include "Mendoza-Justin-Tetris-State.hpp"
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>
#include <optional>
#include <string>

namespace tetris {

bool isKeyboardEvent(const ftxui::Event& event);
std::optional<Action> keyToAction(const ftxui::Event& event);
ftxui::Element renderGame(
    const Game& game, const std::string& notes,
    const std::vector<HighScore>& leaderboard = {},
    const std::string& initials = "", bool scoreSubmitted = false,
    const std::string& leaderboardMessage = "");
ftxui::Dimensions gameLayoutSize(const ftxui::Element& layout);
ftxui::Dimensions gameLayoutSize(const Game& game, const std::string& notes);
bool terminalFits(ftxui::Dimensions terminal, ftxui::Dimensions required);
ftxui::Element renderTerminalTooSmall(ftxui::Dimensions required);

}
