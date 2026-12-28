// Game Tests
// Test board operations, pieces, rotation, line clearing, scoring, level progression, 
// UI rendering, and file I/O. Makes sure all the game mechanics work correctly.

#include "Mendoza-Justin-Tetris-UI.hpp"
#include <ftxui/screen/screen.hpp>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace tetris {

struct GameTestAccess {
  static Piece& piece(Game& game) { return game.piece_; }
  static Board& board(Game& game) { return game.board_; }
};

}

namespace {

void require(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

tetris::Piece makeBlock(int row, int col,
                        tetris::PieceType type = tetris::PieceType::I) {
  tetris::Piece block{};
  block.row = row;
  block.col = col;
  block.type = type;
  block.shape[0][0] = 1;
  return block;
}

std::string renderToString(int width, int height, ftxui::Element element) {
  ftxui::Screen screen(width, height);
  ftxui::Render(screen, std::move(element));
  return screen.ToString();
}

struct TempFile {
  std::filesystem::path path;

  explicit TempFile(const std::string& prefix)
      : path(std::filesystem::temp_directory_path() /
             (prefix + "_" +
              std::to_string(
                  std::chrono::steady_clock::now().time_since_epoch().count()) +
              ".txt")) {}

  ~TempFile() {
    std::error_code error;
    std::filesystem::remove(path, error);
  }

  void write(const std::string& contents) const {
    std::ofstream file(path, std::ios::trunc);
    require(static_cast<bool>(file), "Could not open temporary test file");
    file << contents;
    require(static_cast<bool>(file), "Could not write temporary test file");
  }
};

int topRow(const tetris::Piece& piece) {
  for (std::size_t row = 0; row < tetris::PIECE_SIZE; ++row)
    for (int cell : piece.shape[row])
      if (cell) return piece.row + static_cast<int>(row);
  throw std::runtime_error("Empty piece");
}

void testSpawnPosition() {
  tetris::Game game(tetris::Config{}, 42);
  require(topRow(game.piece()) == 0, "Initial piece must spawn at the top");
  require(game.nextPiece().row == 0, "Preview must retain its position");
}

void testTopOut() {
  tetris::Config config;
  config.boardHeight = 4;
  tetris::Game game(config, 42);
  auto& piece = tetris::GameTestAccess::piece(game);
  piece = {};
  piece.row = -1;
  for (auto& row : piece.shape) row[0] = 1;
  const tetris::Piece obstacle = makeBlock(3, 0);
  auto& board = tetris::GameTestAccess::board(game);
  board.lock(obstacle);

  game.handleAction(tetris::Action::Down);
  require(game.isOver(), "A piece blocked above the board must end the game");
  require(!board.isFilled(0, 0), "A partially hidden piece must not be truncated");
}

void testSpawnCollision() {
  tetris::Config config;
  config.boardHeight = 4;
  tetris::Game game(config, 42);
  int obstacleCol =
      (config.boardWidth - static_cast<int>(tetris::PIECE_SIZE)) / 2;
  for (std::size_t col = 0; col < tetris::PIECE_SIZE; ++col) {
    if (game.nextPiece().shape[1][col]) {
      obstacleCol += static_cast<int>(col);
      break;
    }
  }
  const tetris::Piece obstacle = makeBlock(0, obstacleCol);
  tetris::GameTestAccess::board(game).lock(obstacle);
  auto& piece = tetris::GameTestAccess::piece(game);
  piece = makeBlock(config.boardHeight - 1, 0);
  game.handleAction(tetris::Action::Down);
  require(game.isOver(), "A collision in the top row must end the game at spawn");
}

void testSeededPieces() {
  for (const std::mt19937::result_type seed : {1U, 42U, 12345U}) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<std::size_t> dist(0, tetris::PIECE_COUNT - 1);
    tetris::Game game(tetris::Config{}, seed);
    require(game.piece().type == static_cast<tetris::PieceType>(dist(rng)),
            "Seed must determine the initial piece");
    const auto expectedNext = static_cast<tetris::PieceType>(dist(rng));
    require(game.nextPiece().type == expectedNext,
            "Seed must determine the preview piece");
    bool spawnedNext = false;
    for (int i = 0; i < game.board().height() + 1 && !spawnedNext; ++i) {
      game.handleAction(tetris::Action::Down);
      spawnedNext = game.piece().row == -1;
    }
    require(spawnedNext && !game.isOver() && game.piece().type == expectedNext,
            "Preview piece must become the next active piece");
    require(game.nextPiece().type == static_cast<tetris::PieceType>(dist(rng)),
            "Seed must determine subsequent pieces");
  }
}

tetris::Game gameWithPiece(tetris::PieceType type) {
  for (std::mt19937::result_type seed = 0; seed < 1000; ++seed) {
    tetris::Game game(tetris::Config{}, seed);
    if (game.piece().type == type) return game;
  }
  throw std::runtime_error("Could not select requested piece");
}

void testSrsRotation() {
  for (int type = 0; type < static_cast<int>(tetris::PIECE_COUNT); ++type) {
    auto game = gameWithPiece(static_cast<tetris::PieceType>(type));
    auto& piece = tetris::GameTestAccess::piece(game);
    piece.row = 5;
    const auto original = piece;
    game.handleAction(tetris::Action::RotateCW);
    game.handleAction(tetris::Action::RotateCCW);
    require(piece.shape == original.shape && piece.row == original.row && piece.col == original.col,
            "Opposite rotations must restore each piece");
    for (int i = 0; i < 4; ++i) game.handleAction(tetris::Action::RotateCW);
    require(piece.shape == original.shape && piece.row == original.row && piece.col == original.col,
            "Four rotations must restore each piece");
  }

  auto t = gameWithPiece(tetris::PieceType::T);
  auto& tPiece = tetris::GameTestAccess::piece(t);
  tPiece.row = 5;
  const int initialCol = tPiece.col;
  t.handleAction(tetris::Action::RotateCW);
  tetris::Shape expected{};
  expected[1][1] = expected[2][1] = expected[2][2] = expected[3][1] = 1;
  require(tPiece.shape == expected && tPiece.row == 5 && tPiece.col == initialCol,
          "T must rotate around its SRS center");

  tPiece.col = -1;
  t.handleAction(tetris::Action::RotateCCW);
  require(tPiece.rotation == 0 && tPiece.col == 0 && tPiece.row == 5,
          "T must use the SRS wall kick");

  tPiece.row = t.board().height() - 3;
  tPiece.col = initialCol;
  t.handleAction(tetris::Action::RotateCW);
  require(tPiece.rotation == 1 && tPiece.row == t.board().height() - 4 &&
              tPiece.col == initialCol - 1,
          "T must use the SRS upward floor kick");

  auto tLeft = gameWithPiece(tetris::PieceType::T);
  auto& tLeftPiece = tetris::GameTestAccess::piece(tLeft);
  tLeftPiece.row = tLeft.board().height() - 3;
  const int tLeftCol = tLeftPiece.col;
  tLeft.handleAction(tetris::Action::RotateCCW);
  require(tLeftPiece.rotation == 3 && tLeftPiece.row == tLeft.board().height() - 4 &&
              tLeftPiece.col == tLeftCol + 1,
          "T must use the counter-clockwise SRS floor kick");

  auto i = gameWithPiece(tetris::PieceType::I);
  auto& iPiece = tetris::GameTestAccess::piece(i);
  iPiece.row = i.board().height() - 2;
  const int iCol = iPiece.col;
  i.handleAction(tetris::Action::RotateCW);
  require(iPiece.rotation == 1 && iPiece.row == i.board().height() - 4 &&
              iPiece.col == iCol + 1,
          "I must use its distinct SRS floor kick");
  iPiece.row = 5;
  iPiece.col = -2;
  i.handleAction(tetris::Action::RotateCCW);
  require(iPiece.rotation == 0 && iPiece.col == 0 && iPiece.row == 5,
          "I must use its distinct SRS wall kick");

  auto iLeft = gameWithPiece(tetris::PieceType::I);
  auto& iLeftPiece = tetris::GameTestAccess::piece(iLeft);
  iLeftPiece.row = iLeft.board().height() - 2;
  const int iLeftCol = iLeftPiece.col;
  iLeft.handleAction(tetris::Action::RotateCCW);
  require(iLeftPiece.rotation == 3 && iLeftPiece.row == iLeft.board().height() - 4 &&
              iLeftPiece.col == iLeftCol - 1,
          "I must use its counter-clockwise SRS floor kick");

  auto blocked = gameWithPiece(tetris::PieceType::T);
  auto& blockedPiece = tetris::GameTestAccess::piece(blocked);
  auto& board = tetris::GameTestAccess::board(blocked);
  blockedPiece.row = 5;
  const auto original = blockedPiece;
  for (int row = 0; row < board.height(); ++row) {
    for (int col = 0; col < board.width(); ++col) {
      bool occupied = false;
      tetris::forEachCell(original, [&](int r, int c) {
        occupied = occupied || (r == row && c == col);
      });
      if (!occupied) {
        board.lock(makeBlock(row, col));
      }
    }
  }
  blocked.handleAction(tetris::Action::RotateCW);
  require(blockedPiece.shape == original.shape && blockedPiece.rotation == original.rotation &&
              blockedPiece.row == original.row && blockedPiece.col == original.col,
          "A blocked rotation must leave the piece unchanged");
}

void testElapsedClamp() {
  tetris::Config config;
  config.startingLevel = 11;
  tetris::Game game(config, 42);
  const int initialRow = game.piece().row;
  game.update(std::chrono::hours{24});
  require(game.piece().row == initialRow + 2, "A long frame must be clamped to 250 ms");
  game.update(std::chrono::milliseconds{50});
  require(game.piece().row == initialRow + 3, "The remaining gravity time must be preserved");
  game.update(std::chrono::milliseconds{-100});
  game.update(std::chrono::milliseconds{100});
  require(game.piece().row == initialRow + 4, "Negative elapsed time must not reverse gravity");
}

int countFilledCells(const tetris::Board& board) {
  int count = 0;
  for (int row = 0; row < board.height(); ++row)
    for (int col = 0; col < board.width(); ++col)
      if (board.isFilled(row, col)) ++count;
  return count;
}

void testBoardLineClearing() {
  tetris::Board board(4, 4);
  board.lock(makeBlock(1, 2, tetris::PieceType::J));

  for (int row = 2; row < 4; ++row) {
    for (int col = 0; col < 4; ++col) {
      board.lock(makeBlock(row, col));
    }
  }

  require(board.clearLines() == 2, "Consecutive full rows must both clear");
  require(board.isFilled(3, 2) &&
              board.getFilledType(3, 2) == tetris::PieceType::J &&
              !board.isFilled(2, 2),
          "Line clearing must shift surviving cells and preserve their types");
  require(!board.isFilled(-1, 0) && !board.isFilled(4, 0) &&
              board.getFilledType(-1, 0) == tetris::PieceType::I,
          "Board queries outside the grid must remain safe");
}

void testGhostLanding() {
  for (int type = 0; type < static_cast<int>(tetris::PIECE_COUNT); ++type) {
    auto game = gameWithPiece(static_cast<tetris::PieceType>(type));
    game.handleAction(tetris::Action::Left);
    game.handleAction(tetris::Action::RotateCW);
    const auto original = game.piece();
    const auto floorGhost = game.ghostPiece();
    require(floorGhost.row > original.row && floorGhost.col == original.col &&
                floorGhost.shape == original.shape && floorGhost.rotation == original.rotation,
            "The ghost must preserve the moved and rotated piece's position and shape");
    auto below = floorGhost;
    ++below.row;
    require(!game.board().collides(floorGhost) && game.board().collides(below),
            "The ghost must land immediately above the floor");

    int obstacleCol = 0;
    bool foundColumn = false;
    tetris::forEachCell(original, [&](int, int col) {
      if (!foundColumn) {
        obstacleCol = col;
        foundColumn = true;
      }
    });
    tetris::GameTestAccess::board(game).lock(makeBlock(10, obstacleCol));
    const auto ghost = game.ghostPiece();
    below = ghost;
    ++below.row;
    require(ghost.row < floorGhost.row && !game.board().collides(ghost) &&
                game.board().collides(below),
            "The ghost must stop on top of locked pieces");
    require(game.piece().row == original.row && game.piece().col == original.col &&
                game.piece().shape == original.shape && countFilledCells(game.board()) == 1,
            "Calculating the ghost must not change the game");

    game.handleAction(tetris::Action::HardDrop);
    tetris::forEachCell(ghost, [&](int row, int col) {
      require(game.board().isFilled(row, col) &&
                  game.board().getFilledType(row, col) == original.type,
              "Hard drop must lock the piece at the ghost location");
    });
  }
}

void testGhostRendering() {
  auto game = gameWithPiece(tetris::PieceType::I);
  const auto ghost = game.ghostPiece();
  int activeRow = 0;
  int ghostRow = 0;
  int column = 0;
  bool found = false;
  tetris::forEachCell(game.piece(), [&](int row, int col) {
    if (!found) {
      activeRow = row;
      ghostRow = row + ghost.row - game.piece().row;
      column = col;
      found = true;
    }
  });
  ftxui::Screen screen(80, 30);
  ftxui::Render(screen, tetris::renderGame(game, ""));
  const auto activeCell = screen.at(1 + column * 2, 1 + activeRow);
  const auto ghostCell = screen.at(1 + column * 2, 1 + ghostRow);
  require(!ghostCell.empty() && ghostCell != " " && ghostCell != activeCell,
          "The landing preview must be visible and distinct from the active piece");

  game.handleAction(tetris::Action::Pause);
  ftxui::Screen pausedScreen(80, 30);
  ftxui::Render(pausedScreen, tetris::renderGame(game, ""));
  require(pausedScreen.at(1 + column * 2, 1 + ghostRow) == ghostCell,
          "The landing preview must remain visible while paused");
  game.handleAction(tetris::Action::Pause);

  auto landedGame = game;
  tetris::GameTestAccess::piece(landedGame) = ghost;
  ftxui::Screen landedScreen(80, 30);
  ftxui::Render(landedScreen, tetris::renderGame(landedGame, ""));
  require(landedScreen.at(1 + column * 2, 1 + ghostRow) == activeCell,
          "The active piece must remain visible when it overlaps the ghost");

  game.handleAction(tetris::Action::Quit);
  ftxui::Screen gameOverScreen(80, 30);
  ftxui::Render(gameOverScreen, tetris::renderGame(game, ""));
  require(gameOverScreen.at(1 + column * 2, 1 + ghostRow) != ghostCell,
          "The ghost must not appear after game over");
}

void testHardDropAndRestart() {
  tetris::Config config;
  config.startingLevel = 3;
  tetris::Game game(config, 42);

  game.handleAction(tetris::Action::HardDrop);
  require(countFilledCells(game.board()) > 0,
          "Hard drop must immediately lock the active piece");
  require(!game.isOver(), "Hard drop must allow play to continue when spawn is clear");

  game.handleAction(tetris::Action::Pause);
  require(game.isPaused(), "Pause must take effect before restart");
  game.handleAction(tetris::Action::Restart);
  require(!game.isPaused() && !game.isOver(),
          "Restart must resume a paused game");
  require(countFilledCells(game.board()) == 0 && game.score() == 0 &&
              game.lines() == 0 && game.level() == config.startingLevel &&
              topRow(game.piece()) == 0 && game.nextPiece().row == 0,
          "Restart must clear the board and reset game progress");

  game.handleAction(tetris::Action::Quit);
  require(game.isOver(), "Quit must enter the game-over state");
  game.handleAction(tetris::Action::Restart);
  require(!game.isOver() && countFilledCells(game.board()) == 0,
          "Restart must start a fresh game after game over");
}

void testKeys() {
  using ftxui::Event;
  using tetris::Action;
  require(tetris::isKeyboardEvent(Event::Character('x')),
          "Unmapped character keys must still count as keyboard input");
  require(tetris::isKeyboardEvent(Event::F1),
          "Function keys must count as keyboard input");
  require(!tetris::isKeyboardEvent(Event::Custom),
          "Redraw events must not count as keyboard input");
  const std::pair<char, Action> mappings[] = {
      {'a', Action::Left}, {'d', Action::Right}, {'s', Action::Down},
      {'e', Action::RotateCW}, {'q', Action::RotateCCW},
      {'p', Action::Pause}, {'f', Action::Quit}};
  for (const auto& [key, action] : mappings) {
    require(tetris::keyToAction(Event::Character(key)) == action, "Incorrect lowercase key mapping");
    require(tetris::keyToAction(Event::Character(static_cast<char>(key - 'a' + 'A'))) == action,
            "Uppercase key must match lowercase key");
  }
  require(tetris::keyToAction(Event::Escape) == Action::Quit, "Escape must quit");
  require(tetris::keyToAction(Event::ArrowLeft) == Action::Left, "Left arrow must move left");
  require(tetris::keyToAction(Event::ArrowRight) == Action::Right, "Right arrow must move right");
  require(tetris::keyToAction(Event::ArrowDown) == Action::Down, "Down arrow must move down");
  require(tetris::keyToAction(Event::ArrowUp) == Action::RotateCW, "Up arrow must rotate clockwise");
  require(tetris::keyToAction(Event::Character(' ')) == Action::HardDrop,
          "Space must hard drop");
  require(tetris::keyToAction(Event::Character('r')) == Action::Restart &&
              tetris::keyToAction(Event::Character('R')) == Action::Restart,
          "R must restart in either case");
  require(!tetris::keyToAction(Event::Character('x')), "Unknown keys must be ignored");
}

void testConfigNotes() {
  tetris::Game game(tetris::Config{}, 42);
  const std::string rendered = renderToString(
      160, 80,
      tetris::renderGame(game, "First configuration note\nSecond configuration note\n"));
  const auto first = rendered.find("First configuration note");
  const auto second = rendered.find("Second configuration note");
  require(first != std::string::npos && second != std::string::npos && first < second &&
              rendered.find('\n', first) < second,
          "Configuration notes must appear on separate lines");
}

void testTerminalSize() {
  for (int dimension : {10, 40}) {
    tetris::Config config;
    config.boardWidth = dimension;
    config.boardHeight = dimension;
    tetris::Game game(config, 42);
    const auto required = tetris::gameLayoutSize(game, "");
    require(tetris::terminalFits(required, required),
            "The complete game layout must fit at its required dimensions");
    require(!tetris::terminalFits({required.dimx - 1, required.dimy}, required),
            "One column less than the layout requirement must be too small");
    require(!tetris::terminalFits({required.dimx, required.dimy - 1}, required),
            "One row less than the layout requirement must be too small");

    ftxui::Screen screen(required.dimx, required.dimy);
    ftxui::Render(screen, tetris::renderGame(game, ""));
    const std::string rendered = screen.ToString();
    require(rendered.find("Esc/F: quit") != std::string::npos,
            "The required size must show the game controls");
    require(screen.at(1, dimension + 1) == screen.at(1, 0),
            "The required size must show the bottom board border");
  }

  tetris::Game game(tetris::Config{}, 42);
  const auto plain = tetris::gameLayoutSize(game, "");
  const auto withNotes = tetris::gameLayoutSize(game, std::string(100, 'x'));
  require(withNotes.dimx > plain.dimx,
          "The terminal requirement must include configuration notes");

  game.handleAction(tetris::Action::Pause);
  const auto pausedSize = tetris::gameLayoutSize(game, "");
  const auto paused = renderToString(
      pausedSize.dimx, pausedSize.dimy, tetris::renderGame(game, ""));
  require(paused.find("Press P to resume") != std::string::npos,
          "The required size must include the paused status");

  game.handleAction(tetris::Action::Quit);
  const auto overSize = tetris::gameLayoutSize(game, "");
  const auto over =
      renderToString(overSize.dimx, overSize.dimy, tetris::renderGame(game, ""));
  require(over.find("Enter initials (3 letters)") != std::string::npos &&
              over.find("Esc: exit") != std::string::npos,
          "The required size must include the initials-entry controls");

  const auto warning = renderToString(40, 4, tetris::renderTerminalTooSmall({50, 30}));
  require(warning.find("Terminal too small") != std::string::npos &&
              warning.find("50 x 30") != std::string::npos &&
              warning.find("Esc/F: quit") != std::string::npos,
          "The small-terminal warning must show the size and quit control");
}

std::pair<tetris::Config, std::string> loadTestConfig(const std::string& contents) {
  const TempFile file("tetris_config_test");
  file.write(contents);

  tetris::Config config;
  std::string notes;
  tetris::loadConfiguration(config, file.path.string(), notes);
  return {config, notes};
}

void testDuplicateConfigKeys() {
  const auto defaultFirst = loadTestConfig("board_width = 10\nboard_width = 15\n");
  require(defaultFirst.first.boardWidth == tetris::DEFAULT_BOARD_WIDTH &&
              defaultFirst.second.find("Duplicate key 'board_width'") != std::string::npos,
          "A repeated key must be reported even when its first value is the default");

  const auto invalidFirst = loadTestConfig("board_width = invalid\nboard_width = 15\n");
  require(invalidFirst.first.boardWidth == tetris::DEFAULT_BOARD_WIDTH &&
              invalidFirst.second.find("Duplicate key 'board_width'") != std::string::npos,
          "A repeated key must be reported and ignored after an invalid first value");
}

void testConfigCaseAndComments() {
  const auto parsed = loadTestConfig(
      "  # full-line comment\n"
      "BOARD_WIDTH = 15 # inline comment\n"
      "board_Width = 12\n"
      "BoArD_HeIgHt = 10abc # still invalid\n"
      "SCORE_SINGLE = 50#comment without whitespace\n"
      "unknown_key = 1 # unknown\n");
  require(parsed.first.boardWidth == 15 && parsed.first.singleLineScore == 50,
          "Mixed-case keys and inline comments must be accepted");
  require(parsed.first.boardHeight == tetris::DEFAULT_BOARD_HEIGHT &&
              parsed.second.find("trailing text") != std::string::npos,
          "Inline comments must not hide invalid numeric suffixes");
  require(parsed.second.find("Duplicate key 'board_width'") != std::string::npos &&
              parsed.second.find("Unrecognized option property") != std::string::npos,
          "Case-insensitive duplicates and unknown keys must still be reported");
}

void testConfigValidationRules() {
  struct Case {
    const char* key;
    int tetris::Config::*field;
    int valid;
    int invalid;
    const char* detail;
  };
  const Case cases[] = {
      {"board_width", &tetris::Config::boardWidth, 4, 3,
       "value 3 out of bounds [4, 40]"},
      {"board_height", &tetris::Config::boardHeight, 40, 41,
       "value 41 out of bounds [4, 40]"},
      {"starting_level", &tetris::Config::startingLevel, 2, 0,
       "value must be positive"},
      {"score_single", &tetris::Config::singleLineScore, 0, -1,
       "value cannot be negative"},
      {"score_double", &tetris::Config::doubleLineScore, 0, -1,
       "value cannot be negative"},
      {"score_triple", &tetris::Config::tripleLineScore, 0, -1,
       "value cannot be negative"},
      {"score_tetris", &tetris::Config::tetrisScore, 0, -1,
       "value cannot be negative"},
      {"lines_per_level", &tetris::Config::linesPerLevel, 1, 0,
       "value must be positive"},
  };
  const tetris::Config defaults;
  for (const auto& test : cases) {
    const auto valid = loadTestConfig(std::string(test.key) + " = " +
                                      std::to_string(test.valid) + "\n");
    require(valid.first.*(test.field) == test.valid && valid.second.empty(),
            "Valid configuration values must be applied without warnings");

    const auto invalid = loadTestConfig(std::string(test.key) + " = " +
                                        std::to_string(test.invalid) + "\n");
    const std::string expected = "[Config] Line 1: '" + std::string(test.key) +
                                 "' " + test.detail + ". Keeping default.\n";
    require(invalid.first.*(test.field) == defaults.*(test.field) &&
                invalid.second == expected,
            "Invalid configuration values must retain defaults and exact diagnostics");
  }
}

void testActivePlayTime() {
  using namespace std::chrono_literals;
  const tetris::Config config;
  tetris::Game game(config, 42);
  tetris::ActivePlayTime time;
  time.add(2500ms, game, false, false);
  game.handleAction(tetris::Action::Pause);
  time.add(10s, game, false, false);
  game.handleAction(tetris::Action::Pause);
  time.add(20s, game, false, true);
  time.add(20s, game, true, true);
  time.add(20s, game, true, false);
  time.add(500ms, game, false, false);
  time.add(-1s, game, false, false);
  game.handleAction(tetris::Action::Quit);
  time.add(10s, game, false, false);
  require(time.elapsed() == 3s,
          "Paused, undersized, game-over and negative intervals must not count as play time");

  const TempFile path("tetris_results_test");
  tetris::writeResultsFile(game, config, path.path.string(), time.elapsed());
  std::ifstream file(path.path);
  require(static_cast<bool>(file), "Could not read temporary results file");
  std::ostringstream content;
  content << file.rdbuf();
  file.close();
  require(content.str().find("Time Elapsed: 3 seconds\n") != std::string::npos,
          "The results file must contain only active play time");

  time.reset();
  game.handleAction(tetris::Action::Restart);
  time.add(2s, game, false, false);
  require(time.elapsed() == 2s, "Restart must reset the active play timer");
}

void testLeaderboard() {
  const TempFile path("tetris_leaderboard_test");
  std::string notes;
  auto scores = tetris::loadLeaderboard(path.path.string(), notes);
  require(scores.empty() && notes.empty(),
          "A missing leaderboard must start empty without an error");

  require(tetris::addHighScore(scores, {"AAA", 100}),
          "The first score must enter the leaderboard");
  require(tetris::addHighScore(scores, {"BBB", 250}),
          "A higher score must enter the leaderboard");
  require(tetris::addHighScore(scores, {"CCC", 100}),
          "A tied score must be retained");
  require(scores[0].initials == "BBB" && scores[1].initials == "AAA" &&
              scores[2].initials == "CCC",
          "Scores must be descending, preserving tie order");

  scores.clear();
  for (int score = 20; score >= 1; --score) {
    const std::string initials = "A" + std::string(1, static_cast<char>('A' + score / 26)) +
                                 static_cast<char>('A' + score % 26);
    tetris::addHighScore(scores, {initials, score});
  }
  require(scores.size() == tetris::LEADERBOARD_CAPACITY &&
              scores.front().score == 20 && scores.back().score == 11,
          "The leaderboard must retain only its ten highest scores");
  require(!tetris::addHighScore(scores, {"ZZZ", 10}),
          "Scores below a full leaderboard must not qualify");
  require(tetris::addHighScore(scores, {"ZZZ", 21}) &&
              scores.front().initials == "ZZZ" && scores.back().score == 12,
          "A new high score must be inserted and the lowest score removed");

  tetris::saveLeaderboard(scores, path.path.string());
  notes.clear();
  const auto loaded = tetris::loadLeaderboard(path.path.string(), notes);
  require(notes.empty() && loaded.size() == tetris::LEADERBOARD_CAPACITY &&
              loaded.front().initials == "ZZZ" && loaded.front().score == 21,
          "Leaderboard entries must persist with initials and score");

  path.write("# initials score\n"
             "BAD 100 extra\n"
             "abc 90\n"
             "OKA 80\n");
  notes.clear();
  const auto recovered = tetris::loadLeaderboard(path.path.string(), notes);
  require(recovered.size() == 1 && recovered.front().initials == "OKA" &&
              notes.find("Line 2") != std::string::npos &&
              notes.find("Line 3") != std::string::npos,
          "Malformed leaderboard rows must be skipped and reported");
  bool rejectedInvalidScore = false;
  try {
    tetris::addHighScore(scores, {"bad", 10});
  } catch (const std::invalid_argument&) {
    rejectedInvalidScore = true;
  }
  require(rejectedInvalidScore, "Invalid initials must not enter the leaderboard");

  tetris::Game game(tetris::Config{}, 42);
  const std::string rendered =
      renderToString(120, 45, tetris::renderGame(game, "", loaded));
  require(rendered.find("Leaderboard (top 10)") != std::string::npos &&
              rendered.find("ZZZ  21") != std::string::npos,
          "The rendered game must display the persistent leaderboard");
  require(tetris::gameLayoutSize(tetris::renderGame(game, "", loaded)).dimy >
              tetris::gameLayoutSize(game, "").dimy,
          "Leaderboard rows must contribute to the required terminal height");
}

void testFloor(int height, tetris::Action action) {
  tetris::Config config;
  config.boardHeight = height;
  tetris::Game game(config, 42);
  tetris::GameTestAccess::board(game).lock(makeBlock(height - 1, 0));
  game.handleAction(action);

  auto element = tetris::renderGame(game, "Configuration note");
  ftxui::Screen screen(80, std::max(height + 4, 30));
  ftxui::Render(screen, element);
  require(!screen.at(1, height).empty() && screen.at(1, height) != " ",
          "Bottom board row must be visible");
  require(screen.at(1, height + 1) == screen.at(1, 0),
          "Bottom border must follow the last board row");
  require(screen.at(0, height + 2).empty() || screen.at(0, height + 2) == " ",
          "Board border must not stretch");
}

}

int main() {
  testSpawnPosition();
  testTopOut();
  testSpawnCollision();
  testSeededPieces();
  testSrsRotation();
  testElapsedClamp();
  testBoardLineClearing();
  testGhostLanding();
  testGhostRendering();
  testHardDropAndRestart();
  testKeys();
  testConfigNotes();
  testTerminalSize();
  testDuplicateConfigKeys();
  testConfigCaseAndComments();
  testConfigValidationRules();
  testActivePlayTime();
  testLeaderboard();
  testFloor(4, tetris::Action::Left);
  testFloor(4, tetris::Action::Pause);
  testFloor(4, tetris::Action::Quit);
  testFloor(20, tetris::Action::Pause);
  testFloor(40, tetris::Action::Pause);
  std::cout << "All Tetris tests passed.\n";
} 