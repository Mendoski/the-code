// Game State & Types
// Defines all the core types: Game, Board, Piece, Config. This is where to
// find the structure for how the game state is organized and how pieces work.

#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace tetris {

inline constexpr std::size_t PIECE_SIZE = 4;
inline constexpr std::size_t PIECE_COUNT = 7;

inline constexpr int DEFAULT_BOARD_WIDTH = 10;
inline constexpr int DEFAULT_BOARD_HEIGHT = 20;
inline constexpr int DEFAULT_STARTING_LEVEL = 1;
inline constexpr int DEFAULT_SINGLE_LINE_SCORE = 100;
inline constexpr int DEFAULT_DOUBLE_LINE_SCORE = 300;
inline constexpr int DEFAULT_TRIPLE_LINE_SCORE = 500;
inline constexpr int DEFAULT_TETRIS_SCORE = 800;
inline constexpr int LINES_PER_LEVEL = 10;

inline constexpr char GAME_NAME[] = "Tetris";

using Shape = std::array<std::array<int, PIECE_SIZE>, PIECE_SIZE>;

constexpr char asciiLower(char ch) {
  return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
}

enum class PieceType {
  I = 0,  // Cyan
  O = 1,  // Yellow
  T = 2,  // Purple
  S = 3,  // Green
  Z = 4,  // Red
  J = 5,  // Blue
  L = 6   // Orange
};

struct Piece {
  Shape shape{};
  int row = 0;
  int col = 0;
  PieceType type = PieceType::I;
  int rotation = 0;
};

template <typename Fn>
void forEachCell(const Piece& piece, Fn fn) {
  for (std::size_t row = 0; row < PIECE_SIZE; ++row) {
    for (std::size_t col = 0; col < PIECE_SIZE; ++col) {
      if (piece.shape[row][col]) {
        fn(piece.row + static_cast<int>(row), piece.col + static_cast<int>(col));
      }
    }
  }
}

struct Config {
  int boardWidth = DEFAULT_BOARD_WIDTH;
  int boardHeight = DEFAULT_BOARD_HEIGHT;
  int startingLevel = DEFAULT_STARTING_LEVEL;
  int singleLineScore = DEFAULT_SINGLE_LINE_SCORE;
  int doubleLineScore = DEFAULT_DOUBLE_LINE_SCORE;
  int tripleLineScore = DEFAULT_TRIPLE_LINE_SCORE;
  int tetrisScore = DEFAULT_TETRIS_SCORE;
  int linesPerLevel = LINES_PER_LEVEL;
};

struct HighScore {
  std::string initials;
  long long score = 0;
};

inline constexpr std::size_t LEADERBOARD_CAPACITY = 10;

enum class Action {
  Left,
  Right,
  Down,
  RotateCW,
  RotateCCW,
  HardDrop,
  Pause,
  Restart,
  Quit
};
enum class GameStatus { Playing, Paused, GameOver };

class Board {
 public:
  Board(int width, int height);

  int width() const;
  int height() const;
  bool isFilled(int row, int col) const;
  PieceType getFilledType(int row, int col) const;
  bool collides(const Piece& piece) const;
  void lock(const Piece& piece);
  int clearLines();
  
 private:
  int width_ = 0;
  int height_ = 0;
   std::vector<std::vector<std::optional<PieceType>>> cells_;
};

class Game {
 public:
  explicit Game(const Config& config);
  Game(const Config& config, std::mt19937::result_type seed);

  long long score() const;
  int lines() const;
  int level() const;
  bool isOver() const;
  bool isPaused() const;
  const Board& board() const;
  const Piece& piece() const;
  const Piece& nextPiece() const;
  Piece ghostPiece() const;

  void handleAction(Action action);
  void update(std::chrono::milliseconds elapsed);

 private:
  friend struct GameTestAccess;

  int gravityInterval() const;
  void restart();
  bool tryMove(int rowDelta, int colDelta);
  void rotate(bool clockwise);
  void stepDown();
  void spawnPiece();

  Config config_;
  Board board_;
  Piece piece_{};
  Piece nextPiece_{};
  long long score_ = 0;
  int lines_ = 0;
  int level_ = 0;
  int gravityMs_ = 0;
  GameStatus status_ = GameStatus::Playing;
  std::mt19937 rng_;
};

class ActivePlayTime {
 public:
  void add(std::chrono::steady_clock::duration elapsed, const Game& game,
           bool wasTooSmall, bool tooSmall);
  void reset();
  std::chrono::steady_clock::duration elapsed() const;

 private:
  std::chrono::steady_clock::duration elapsed_{};
};

void loadConfiguration(Config& config, const std::string& filename,
                       std::string& notes);
void writeResultsFile(const Game& game, const Config& config,
                      const std::string& filename,
                      std::chrono::steady_clock::duration elapsed);
std::vector<HighScore> loadLeaderboard(const std::string& filename,
                                       std::string& notes);
bool addHighScore(std::vector<HighScore>& leaderboard, HighScore entry);
void saveLeaderboard(const std::vector<HighScore>& leaderboard,
                     const std::string& filename);
}
