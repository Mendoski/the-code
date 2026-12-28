// Game Display & Input
// Visualizes the board, falling pieces, ghost piece preview,
// score, level, next piece, and leaderboard. 
// Also handles keyboard input and maps it to game actions.

#include "Mendoza-Justin-Tetris-UI.hpp"
#include <ftxui/dom/canvas.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/node.hpp>
#include <sstream>
#include <utility>

namespace tetris {
namespace {

constexpr int CELL_PX = 4;

ftxui::Color getPieceColor(PieceType type) {
  using namespace ftxui;
  switch (type) {
    case PieceType::I: return Color::Cyan;
    case PieceType::O: return Color::Yellow;
    case PieceType::T: return Color::Magenta;
    case PieceType::S: return Color::Green;
    case PieceType::Z: return Color::Red;
    case PieceType::J: return Color::Blue;
    case PieceType::L: return Color::RGB(255, 165, 0);
    default: return Color::White;
  }
}

}

bool isKeyboardEvent(const ftxui::Event& event) {
  using ftxui::Event;
  return event != Event::Custom && !event.is_mouse() &&
         !event.is_cursor_position() && !event.is_cursor_shape() &&
         !event.IsTerminalNameVersion() && !event.IsTerminalEmulator() &&
         !event.IsTerminalCapabilities();
}

std::optional<Action> keyToAction(const ftxui::Event& event) {
  using ftxui::Event;
  if (event == Event::ArrowLeft) return Action::Left;
  if (event == Event::ArrowRight) return Action::Right;
  if (event == Event::ArrowDown) return Action::Down;
  if (event == Event::ArrowUp) return Action::RotateCW;
  if (event == Event::Escape) return Action::Quit;
  if (!event.is_character()) return std::nullopt;
  const std::string key = event.character();
  if (key.size() != 1) return std::nullopt;
  switch (asciiLower(key[0])) {
    case 'a': return Action::Left;
    case 'd': return Action::Right;
    case 's': return Action::Down;
    case 'e': return Action::RotateCW;
    case 'q': return Action::RotateCCW;
    case ' ': return Action::HardDrop;
    case 'p': return Action::Pause;
    case 'r': return Action::Restart;
    case 'f': return Action::Quit;
    default: return std::nullopt;
  }
}

ftxui::Element renderGame(const Game& game, const std::string& notes,
                          const std::vector<HighScore>& leaderboard,
                          const std::string& initials, bool scoreSubmitted,
                          const std::string& leaderboardMessage) {
  using namespace ftxui;
  const Board& board = game.board();

  const auto fillCell = [](Canvas& canvas, int row, int col, const Color& color) {
    for (int dy = 0; dy < CELL_PX; ++dy)
      for (int dx = 0; dx < CELL_PX; ++dx)
        canvas.DrawBlock(col * CELL_PX + dx, row * CELL_PX + dy, true, color);
  };

  const auto fillLockedCell = [](Canvas& canvas, int row, int col, const Color& fill) {
    for (int dy = 0; dy < CELL_PX; ++dy) {
      for (int dx = 0; dx < CELL_PX; ++dx) {
        const bool isOutline = (dx == 0 || dy == 0 || dx == CELL_PX - 1 || dy == CELL_PX - 1);
        canvas.DrawBlock(col * CELL_PX + dx, row * CELL_PX + dy, true,
                         isOutline ? Color::GrayDark : fill);
      }
    }
  };

  const auto fillGhostCell = [](Canvas& canvas, int row, int col, const Color& color) {
    for (int dy = 0; dy < CELL_PX; ++dy) {
      for (int dx = 0; dx < CELL_PX; ++dx) {
        if (dx == 0 || dy == 0 || dx == CELL_PX - 1 || dy == CELL_PX - 1) {
          canvas.DrawPoint(col * CELL_PX + dx, row * CELL_PX + dy, true, color);
        }
      }
    }
  };

  auto field = canvas(board.width() * CELL_PX, board.height() * CELL_PX,
                      [&, fillCell, fillLockedCell, fillGhostCell](Canvas& canvas) {
    for (int row = 0; row < board.height(); ++row)
      for (int col = 0; col < board.width(); ++col)
        if (board.isFilled(row, col)) {
          PieceType type = board.getFilledType(row, col);
          fillLockedCell(canvas, row, col, getPieceColor(type));
        }
    if (!game.isOver()) {
      const Piece ghost = game.ghostPiece();
      if (ghost.row != game.piece().row) {
        forEachCell(ghost, [&](int row, int col) {
          if (row >= 0 && row < board.height() && col >= 0 && col < board.width())
            fillGhostCell(canvas, row, col, getPieceColor(ghost.type));
        });
      }
    }
    forEachCell(game.piece(), [&](int row, int col) {
      if (row >= 0 && row < board.height() && col >= 0 && col < board.width())
        fillCell(canvas, row, col, getPieceColor(game.piece().type));
    });
  });
  
  auto nextPreview = canvas(PIECE_SIZE * CELL_PX, PIECE_SIZE * CELL_PX, [&, fillCell](Canvas& canvas) {
    forEachCell(game.nextPiece(), [&](int row, int col) {
      fillCell(canvas, row, col, getPieceColor(game.nextPiece().type));
    });
  });

  Element status = vbox({
      text(GAME_NAME) | bold,
      separator(),
      text("Score: " + std::to_string(game.score())),
      text("Level: " + std::to_string(game.level())),
      text("Lines: " + std::to_string(game.lines())),
      separator(),
      text("Next:"),
      nextPreview | border,
      separator(),
      text("Left/Right or A/D: move"),
      text("Down/S: soft drop"),
      text("Space: hard drop"),
      text("Up/E: rotate clockwise"),
      text("Q: rotate counter-clockwise"),
      text("P: pause/resume"),
      text("R: restart"),
      text("Esc/F: quit"),
  });
  if (game.isPaused()) {
    status = vbox({
        status,
        separator(),
        text("PAUSED") | bold | color(Color::Yellow),
        text("Press P to resume"),
    });
  }
  if (game.isOver()) {
    Elements gameOver = {
        status,
        separator(),
        text("GAME OVER") | bold | color(Color::Red),
    };
    if (scoreSubmitted) {
      gameOver.push_back(text("R: restart; any other key exits"));
    } else {
      gameOver.push_back(text("Enter initials (3 letters): " + initials));
      gameOver.push_back(text("Enter: save score; Esc: exit"));
    }
    if (!leaderboardMessage.empty()) {
      gameOver.push_back(text(leaderboardMessage));
    }
    status = vbox(std::move(gameOver));
  }
  if (!leaderboard.empty()) {
    Elements rows{separator(), text("Leaderboard (top 10)") | bold};
    for (std::size_t i = 0; i < leaderboard.size(); ++i) {
      const auto& entry = leaderboard[i];
      rows.push_back(text(std::to_string(i + 1) + ". " + entry.initials + "  " +
                          std::to_string(entry.score)));
    }
    status = vbox({status, vbox(std::move(rows))});
  }
  if (!notes.empty()) {
    Elements noteElements;
    std::istringstream input(notes);
    std::string line;
    while (std::getline(input, line)) noteElements.push_back(text(line));
    status = vbox({status, separator(), vbox(std::move(noteElements))});
  }

  auto boardView = vbox({field | border, filler()});
  return hbox({boardView, vbox({status | border, filler()})});
}

ftxui::Dimensions gameLayoutSize(const ftxui::Element& layout) {
  layout->ComputeRequirement();
  const auto requirement = layout->requirement();
  return {requirement.min_x, requirement.min_y};
}

ftxui::Dimensions gameLayoutSize(const Game& game, const std::string& notes) {
  return gameLayoutSize(renderGame(game, notes));
}

bool terminalFits(ftxui::Dimensions terminal, ftxui::Dimensions required) {
  return terminal.dimx >= required.dimx && terminal.dimy >= required.dimy;
}

ftxui::Element renderTerminalTooSmall(ftxui::Dimensions required) {
  using namespace ftxui;
  return vbox({
      text("Terminal too small") | bold | color(Color::Yellow),
      text("Enlarge to " + std::to_string(required.dimx) + " x " +
           std::to_string(required.dimy)),
      text("Game paused"),
      text("Esc/F: quit"),
  });
}

}
