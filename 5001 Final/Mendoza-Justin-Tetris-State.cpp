// Game Logic & State
// Handles the game board, pieces, rotation with wall kicks,
// line clearing, scoring, collision detection, and all the core gameplay mechanics.

#include "Mendoza-Justin-Tetris-State.hpp"
#include <algorithm>
#include <cstdint>
#include <random>

namespace tetris {
namespace {

constexpr std::size_t LAST_PIECE_INDEX = PIECE_COUNT - 1;

constexpr int STEP_LEFT = -1;
constexpr int STEP_RIGHT = 1;
constexpr int STEP_DOWN = 1;
constexpr int SPAWN_ROW = -1;

constexpr int BASE_GRAVITY_MS = 800;
constexpr int GRAVITY_STEP_MS = 70;
constexpr int MIN_GRAVITY_MS = 100;

constexpr std::chrono::milliseconds MAX_FRAME_TIME{250};

constexpr Shape createShapeFromMask(std::uint16_t mask) {
  Shape shape{};
  for (std::size_t row = 0; row < PIECE_SIZE; ++row) {
    for (std::size_t col = 0; col < PIECE_SIZE; ++col) {
      const std::size_t bit = PIECE_SIZE * PIECE_SIZE - 1 - (row * PIECE_SIZE + col);
      shape[row][col] = static_cast<int>((mask >> bit) & 1U);
    }
  }
  return shape;
}

constexpr std::array<Shape, PIECE_COUNT> PREBUILT_SHAPES = {
    createShapeFromMask(0x0F00),
    createShapeFromMask(0x0660),
    createShapeFromMask(0x04E0),
    createShapeFromMask(0x06C0),
    createShapeFromMask(0x0C60),
    createShapeFromMask(0x08E0),
    createShapeFromMask(0x02E0)};

struct Kick {
  int col;
  int up;
};

using KickTests = std::array<Kick, 5>;

constexpr std::array<KickTests, 8> JLSTZ_KICKS = {{
    {{{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}}},
    {{{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}}},
    {{{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}}},
    {{{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}}},
    {{{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}}},
    {{{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}}},
    {{{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}}},
    {{{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}}},
}};

constexpr std::array<KickTests, 8> I_KICKS = {{
    {{{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}}},
    {{{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}}},
    {{{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}}},
    {{{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}}},
    {{{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}}},
    {{{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}}},
    {{{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}}},
    {{{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}}},
}};

static_assert([] {
  for (const Shape& shape : PREBUILT_SHAPES) {
    bool secondRowFilled = false;
    for (std::size_t col = 0; col < PIECE_SIZE; ++col) {
      if (shape[0][col]) return false;
      secondRowFilled = secondRowFilled || shape[1][col];
    }
    if (!secondRowFilled) return false;
  }
  return true;
}());

std::size_t idx(int value) {
  if (value < 0) {
    throw std::out_of_range("Array index must not be negative: " + std::to_string(value));
  }
  return static_cast<std::size_t>(value);
}

Piece randomPiece(std::mt19937& rng) {
  std::uniform_int_distribution<std::size_t> dist(0, LAST_PIECE_INDEX);
  Piece piece;
  std::size_t typeIdx = dist(rng);
  piece.shape = PREBUILT_SHAPES[typeIdx];
  piece.type = static_cast<PieceType>(typeIdx);
  return piece;
}

Piece rotatedPiece(const Piece& piece, bool clockwise) {
  Piece rotated = piece;
  rotated.shape = {};
  const std::size_t firstRow = piece.type == PieceType::I ? 0 : 1;
  const std::size_t size = piece.type == PieceType::I ? PIECE_SIZE : PIECE_SIZE - 1;
  for (std::size_t row = firstRow; row < firstRow + size; ++row) {
    for (std::size_t col = 0; col < size; ++col) {
      const std::size_t relativeRow = row - firstRow;
      if (clockwise) {
        rotated.shape[firstRow + col][size - 1 - relativeRow] = piece.shape[row][col];
      } else {
        rotated.shape[firstRow + size - 1 - col][relativeRow] = piece.shape[row][col];
      }
    }
  }
  rotated.rotation = (piece.rotation + (clockwise ? 1 : 3)) % 4;
  return rotated;
}

int scoreForLineClear(int lines, const Config& config) {
  switch (lines) {
    case 1: return config.singleLineScore;
    case 2: return config.doubleLineScore;
    case 3: return config.tripleLineScore;
    case 4: return config.tetrisScore;
    default: return 0;
  }
}

}

void ActivePlayTime::add(std::chrono::steady_clock::duration elapsed, const Game& game,
                         bool wasTooSmall, bool tooSmall) {
  if (!game.isPaused() && !game.isOver() && !wasTooSmall && !tooSmall &&
      elapsed > std::chrono::steady_clock::duration::zero()) {
    elapsed_ += elapsed;
  }
}

void ActivePlayTime::reset() { elapsed_ = {}; }

std::chrono::steady_clock::duration ActivePlayTime::elapsed() const {
  return elapsed_;
}

Board::Board(int width, int height)
    : width_(width), height_(height) {
  if (width <= 0 || height <= 0) {
    throw std::invalid_argument("Board dimensions must be positive: width=" + std::to_string(width) + ", height=" + std::to_string(height));
  }
  cells_.resize(static_cast<std::size_t>(height_));
  for (auto& row : cells_) {
    row.resize(static_cast<std::size_t>(width_));
  }
}

int Board::width() const { return width_; }
int Board::height() const { return height_; }
bool Board::isFilled(int row, int col) const {
  if (row < 0 || row >= height_ || col < 0 || col >= width_) {
    return false;
  }
  return cells_[idx(row)][idx(col)].has_value();
}

PieceType Board::getFilledType(int row, int col) const {
  if (row < 0 || row >= height_ || col < 0 || col >= width_) {
    return PieceType::I;
  }
  return cells_[idx(row)][idx(col)].value_or(PieceType::I);
}

bool Board::collides(const Piece& piece) const {
  bool hit = false;
  forEachCell(piece, [&](int row, int col) {
    if (col < 0 || col >= width_ || row >= height_) {
      hit = true;
    } else if (row >= 0 && isFilled(row, col)) {
      hit = true;
    }
  });
  return hit;
}

void Board::lock(const Piece& piece) {
  forEachCell(piece, [&](int row, int col) {
    if (row >= 0 && row < height_ && col >= 0 && col < width_) {
      cells_[idx(row)][idx(col)] = piece.type;
    }
  });
}

int Board::clearLines() {
  int cleared = 0;
  for (int row = height_ - 1; row >= 0; --row) {
    if (std::all_of(cells_[idx(row)].begin(), cells_[idx(row)].end(),
                    [](const auto& cell) { return cell.has_value(); })) {
      cells_.erase(cells_.begin() + row);
      cells_.insert(cells_.begin(),
                    std::vector<std::optional<PieceType>>(idx(width_)));
      ++cleared;
      ++row;
    }
  }
  return cleared;
}

Game::Game(const Config& config)
    : Game(config, std::random_device{}()) {}

Game::Game(const Config& config, std::mt19937::result_type seed)
    : config_(config),
      board_(config.boardWidth, config.boardHeight),
      level_(config.startingLevel),
      rng_(seed) {
  nextPiece_ = randomPiece(rng_);
  spawnPiece();
}

long long Game::score() const { return score_; }
int Game::lines() const { return lines_; }
int Game::level() const { return level_; }
bool Game::isOver() const { return status_ == GameStatus::GameOver; }
bool Game::isPaused() const { return status_ == GameStatus::Paused; }
const Board& Game::board() const { return board_; }
const Piece& Game::piece() const { return piece_; }
const Piece& Game::nextPiece() const { return nextPiece_; }

Piece Game::ghostPiece() const {
  Piece ghost = piece_;
  Piece moved = ghost;
  ++moved.row;
  while (!board_.collides(moved)) {
    ghost = moved;
    ++moved.row;
  }
  return ghost;
}

void Game::handleAction(Action action) {
  if (action == Action::Restart) {
    restart();
    return;
  }
  if (isOver()) return;
  if (action == Action::Pause) {
    status_ = isPaused() ? GameStatus::Playing : GameStatus::Paused;
    return;
  }
  if (action == Action::Quit) {
    status_ = GameStatus::GameOver;
    return;
  }
  if (isPaused()) return;

  switch (action) {
    case Action::Pause:
    case Action::Restart:
    case Action::Quit: break;
    case Action::Left: tryMove(0, STEP_LEFT); break;
    case Action::Right: tryMove(0, STEP_RIGHT); break;
    case Action::Down: stepDown(); gravityMs_ = 0; break;
    case Action::HardDrop:
      piece_ = ghostPiece();
      stepDown();
      gravityMs_ = 0;
      break;
    case Action::RotateCW: rotate(true); break;
    case Action::RotateCCW: rotate(false); break;
  }
}

void Game::restart() {
  board_ = Board(config_.boardWidth, config_.boardHeight);
  score_ = 0;
  lines_ = 0;
  level_ = config_.startingLevel;
  gravityMs_ = 0;
  status_ = GameStatus::Playing;
  nextPiece_ = randomPiece(rng_);
  spawnPiece();
}

void Game::update(std::chrono::milliseconds elapsed) {
  if (status_ != GameStatus::Playing) return;
  elapsed = std::clamp(elapsed, std::chrono::milliseconds{0}, MAX_FRAME_TIME);
  gravityMs_ += static_cast<int>(elapsed.count());
  const int interval = gravityInterval();
  while (gravityMs_ >= interval && status_ == GameStatus::Playing) {
    gravityMs_ -= interval;
    stepDown();
  }
}

int Game::gravityInterval() const {
  return std::max(MIN_GRAVITY_MS, BASE_GRAVITY_MS - (level_ - 1) * GRAVITY_STEP_MS);
}

bool Game::tryMove(int rowDelta, int colDelta) {
  Piece moved = piece_;
  moved.row += rowDelta;
  moved.col += colDelta;
  if (board_.collides(moved)) return false;
  piece_ = moved;
  return true;
}

void Game::rotate(bool clockwise) {
  if (piece_.type == PieceType::O) return;
  const Piece rotated = rotatedPiece(piece_, clockwise);
  const auto& kicks = piece_.type == PieceType::I ? I_KICKS : JLSTZ_KICKS;
  const auto index = static_cast<std::size_t>(piece_.rotation * 2 + (clockwise ? 0 : 1));
  for (const Kick& kick : kicks[index]) {
    Piece kicked = rotated;
    kicked.col += kick.col;
    kicked.row -= kick.up;
    if (!board_.collides(kicked)) {
      piece_ = kicked;
      return;
    }
  }
}

void Game::stepDown() {
  if (tryMove(STEP_DOWN, 0)) return;

  bool aboveBoard = false;
  forEachCell(piece_, [&](int row, int) {
    if (row < 0) aboveBoard = true;
  });
  if (aboveBoard) {
    status_ = GameStatus::GameOver;
    return;
  }

  board_.lock(piece_);
  const int cleared = board_.clearLines();
  lines_ += cleared;
  score_ += static_cast<long long>(scoreForLineClear(cleared, config_)) * level_;
  level_ = config_.startingLevel + lines_ / config_.linesPerLevel;
  spawnPiece();
}

void Game::spawnPiece() {
  piece_ = nextPiece_;
  piece_.row = SPAWN_ROW;
  piece_.col = (config_.boardWidth - static_cast<int>(PIECE_SIZE)) / 2;
  nextPiece_ = randomPiece(rng_);
  nextPiece_.row = 0;
  nextPiece_.col = 0;
  if (board_.collides(piece_)) status_ = GameStatus::GameOver;
}

}
