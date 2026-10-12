#include <array>
#include <cassert>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr const char* CONFIG_FILE = "Mendoza-Justin-Tetris-Config.txt";
constexpr const char* RESULTS_FILE = "Tetris-Results.txt";
constexpr const char* DATE_FORMAT = "%Y-%m-%d";
constexpr const char* GAME_NAME = "Tetris";

constexpr std::size_t DATE_BUFFER_SIZE = 16;
constexpr std::size_t PIECE_SIZE = 4;
constexpr std::size_t PIECE_COUNT = 7;
constexpr std::size_t LAST_PIECE_INDEX = PIECE_COUNT - 1;
constexpr std::size_t LAST_CELL_INDEX = PIECE_SIZE - 1;

constexpr int DEFAULT_BOARD_WIDTH = 10;
constexpr int DEFAULT_BOARD_HEIGHT = 20;
constexpr int DEFAULT_STARTING_LEVEL = 1;
constexpr int DEFAULT_LINE_SCORE = 100;
constexpr int LINES_PER_LEVEL = 5;

constexpr int MIN_PLAYABLE_DIM = 4;
constexpr int MAX_PLAYABLE_DIM = 40;
constexpr int CENTER_DIVISOR = 2;
constexpr int STEP_LEFT = -1;
constexpr int STEP_RIGHT = 1;
constexpr int STEP_DOWN = 1;
constexpr int NO_STEP = 0;
constexpr int SPAWN_ROW = 0;

constexpr char EMPTY_CELL = '.';
constexpr char FILLED_CELL = '#';
constexpr char PIECE_CELL = '@';
constexpr char ASSIGN_CHAR = '=';
constexpr char BORDER_CORNER = '+';
constexpr char BORDER_HORIZONTAL = '-';
constexpr char BORDER_VERTICAL = '|';

constexpr char KEY_LEFT = 'a';
constexpr char KEY_RIGHT = 'd';
constexpr char KEY_DOWN = 's';
constexpr char KEY_ROTATE_CW = 'e';
constexpr char KEY_ROTATE_CCW = 'q';
constexpr char KEY_QUIT = 'f';

using Shape = std::array<std::array<int, PIECE_SIZE>, PIECE_SIZE>;

struct Piece {
  Shape shape{};
  int row = 0;
  int col = 0;
};

struct Config {
  int boardWidth = DEFAULT_BOARD_WIDTH;
  int boardHeight = DEFAULT_BOARD_HEIGHT;
  int startingLevel = DEFAULT_STARTING_LEVEL;
  int pointsPerLine = DEFAULT_LINE_SCORE;
  int linesPerLevel = LINES_PER_LEVEL;
};

struct Game {
  long long score = 0;              
  std::vector<std::string> board;   
  Piece piece;                      
  int lines = 0;                    
  int currentLevel = 0;             
  bool over = false;
  std::array<char, 7> padding{};  // Using  this for memory alignment and to avoid potential padding issues
};

enum class Action { Left, Right, Down, RotateCW, RotateCCW, Quit, None };

// constExpr format here to allow compile-time creation of Tetris piece shapes
constexpr Shape createShapeFromMask(std::uint16_t mask) {
  Shape shape{};
  for (std::size_t r = 0; r < PIECE_SIZE; ++r) {
    for (std::size_t c = 0; c < PIECE_SIZE; ++c) {
      const std::size_t bit = PIECE_SIZE * PIECE_SIZE - 1 - (r * PIECE_SIZE + c);
      shape[r][c] = static_cast<int>((mask >> bit) & 1U);
    }
  }
  return shape;
}

// Game peices represented as 16-bit masks and converted into binary at compile-time
constexpr std::array<Shape, PIECE_COUNT> PREBUILT_SHAPES = {
  createShapeFromMask(0x0F00), // I
  createShapeFromMask(0x0660), // O
  createShapeFromMask(0x0710), // T
  createShapeFromMask(0x0360), // S
  createShapeFromMask(0x0630), // Z
  createShapeFromMask(0x0622), // J
  createShapeFromMask(0x0740)  // L
};
  
std::size_t idx(int v) {
  assert(v >= 0 && "array index must not be negative");
  return static_cast<std::size_t>(v);
}


std::string loadTextFileFromDisk(const std::filesystem::path& path) {
  if (!std::filesystem::exists(path)) {
    return ""; 
  }
  
  const auto fileSize = std::filesystem::file_size(path);
  std::string content(fileSize, '\0');

  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error("Failed to open file stream for: " + path.string());
  }

  file.read(content.data(), static_cast<std::streamsize>(fileSize));
  const std::streamsize actualBytes = file.gcount();
  content.resize(static_cast<std::size_t>(actualBytes));
  return content;
}

// Parameters from the configuration file are loaded into the game config struct
// The configuration file should have key-value pairs in the format: key=value
void loadConfiguration(Config& config, const std::string& filename) {
  assert(!filename.empty() && "config filename must not be empty");

  std::string content = loadTextFileFromDisk(filename);
  if (content.empty()) {
    std::cout << "[Config] '" << filename << "' not found or empty. Using defaults.\n";
    return;
  }
  
  std::stringstream ss(content);
  std::string line;
  while (std::getline(ss, line)) {
    if (line.empty()) continue;
    const std::size_t eq = line.find(ASSIGN_CHAR);
    if (eq == std::string::npos) continue;

    std::string key = line.substr(0, eq);
    std::string valueStr = line.substr(eq + 1);
    int value = 0;
    try {
      value = std::stoi(valueStr);
    } catch (const std::exception&) {
      // If a value cannot be converted to an integer, catch the exception and skip it
      std::cout << "[Config] Bad value for '" << key << "'. Keeping default.\n";
      continue;
    }

    // Using if here instead of a switch because we need to check value ranges as well
    if (key == "board_width" && value >= MIN_PLAYABLE_DIM && value <= MAX_PLAYABLE_DIM) config.boardWidth = value;
    if (key == "board_height" && value >= MIN_PLAYABLE_DIM && value <= MAX_PLAYABLE_DIM) config.boardHeight = value;
    if (key == "starting_level" && value > 0) config.startingLevel = value;
    if (key == "points_per_line" && value >= 0) config.pointsPerLine = value;
    if (key == "lines_per_level" && value > 0) config.linesPerLevel = value;
  }
}
    
void writeResultsFile(const Game& g, const Config& config, const std::string& filename, std::chrono::steady_clock::time_point startTime) {
  assert(!filename.empty() && "results filename must not be empty");

  std::ofstream out(filename);
  if (!out) {
    throw std::runtime_error("Failed to open output stream for writing: " + filename);
  }

  const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - startTime);
  
  // Serves as ross-platform safe local time gathering
  const std::time_t now = std::time(nullptr);
  std::tm local{};
#ifdef _WIN32
  localtime_s(&local, &now);
#else
  localtime_r(&now, &local);
#endif
  std::string dateBuf(DATE_BUFFER_SIZE, '\0');
  dateBuf.resize(std::strftime(dateBuf.data(), dateBuf.size(), DATE_FORMAT, &local));
  std::stringstream ss;
  ss << GAME_NAME << " Results\n"
     << "Date: " << dateBuf << '\n'
     << "Score: " << g.score << '\n'
     << "Levels Completed: " << (g.currentLevel - config.startingLevel) << '\n'
     << "Lines Cleared: " << g.lines << '\n'
     << "Time Elapsed: " << elapsed.count() << " seconds\n";

  std::string outStr = ss.str();
  out.write(outStr.data(), static_cast<std::streamsize>(outStr.size()));
}

template <typename Fn>
void forEachCell(const Piece& p, Fn fn) {
  for (std::size_t r = 0; r < PIECE_SIZE; ++r)
    for (std::size_t c = 0; c < PIECE_SIZE; ++c)
      if (p.shape[r][c])
        fn(p.row + static_cast<int>(r), p.col + static_cast<int>(c));
}

// Here we check if the current piece collides with the board boundaries or filled cells
bool collides(const Game& g, const Config& config, const Piece& p) {
  assert(g.board.size() == idx(config.boardHeight));
  bool hit = false;
  forEachCell(p, [&](int br, int bc) {
    if (bc < 0 || (bc >= config.boardWidth) || (br >= config.boardHeight)) {
      hit = true;
    } else if ((br >= 0) && (g.board[idx(br)][idx(bc)] != EMPTY_CELL)) {
      hit = true;
    }
  });
  return hit;
}

// Both clockwise and counter-clockwise rotations of a piece
Piece rotatedCW(const Piece& p) {
  Piece out = p;
  for (std::size_t r = 0; r < PIECE_SIZE; ++r)
    for (std::size_t c = 0; c < PIECE_SIZE; ++c)
      out.shape[c][LAST_CELL_INDEX - r] = p.shape[r][c];
  return out;
}

Piece rotatedCCW(const Piece& p) {
  Piece out = p;
  for (std::size_t r = 0; r < PIECE_SIZE; ++r)
    for (std::size_t c = 0; c < PIECE_SIZE; ++c)
      out.shape[LAST_CELL_INDEX - c][r] = p.shape[r][c];
  return out;
}

// Prebuilt shapes for all Tetris pieces
Shape randomShape(std::mt19937& rng) {
  std::uniform_int_distribution<std::size_t> dist(0, LAST_PIECE_INDEX);
  return PREBUILT_SHAPES[dist(rng)];
}

// Spawns a new piece at the top of the board and checks for immediate collision
void spawnPiece(Game& g, const Config& config, std::mt19937& rng) {
  g.piece.shape = randomShape(rng);
  g.piece.row = SPAWN_ROW;
  g.piece.col = (config.boardWidth - static_cast<int>(PIECE_SIZE)) / CENTER_DIVISOR;
  if (collides(g, config, g.piece)) g.over = true;
}

void lockPiece(Game& g, const Config& config) {
  assert(!g.board.empty());
  forEachCell(g.piece, [&](int br, int bc) {
    if (br >= 0 && br < config.boardHeight && bc >= 0 && bc < config.boardWidth) {
      g.board[idx(br)][idx(bc)] = FILLED_CELL;
    }
  });
}

// Clears any fully filled lines from the board and returns the number of lines cleared
int clearLines(Game& g, const Config& config) {
  int cleared = 0;
  std::size_t r = 0;
  const std::string emptyRow(idx(config.boardWidth), EMPTY_CELL);
  while (r < g.board.size()) {
    if (g.board[r].find(EMPTY_CELL) != std::string::npos) { ++r; continue; }
    g.board.erase(g.board.begin() + static_cast<std::ptrdiff_t>(r));
    g.board.insert(g.board.begin(), emptyRow);
    ++cleared;
  }
  return cleared;
}

// Builds out the initial game state, including the board and the first piece
void initGame(Game& g, const Config& config, std::mt19937& rng) {
  assert(config.boardHeight > 0 && config.boardWidth > 0 && "invalid board size");
  g.currentLevel = config.startingLevel;
  g.board.assign(idx(config.boardHeight), std::string(idx(config.boardWidth), EMPTY_CELL));
  spawnPiece(g, config, rng);
}

Action readInput() {
  std::cout << "[" << KEY_LEFT << "]left [" << KEY_RIGHT << "]right [" 
            << KEY_DOWN << "]down [" << KEY_ROTATE_CCW << "]rotate CCW [" 
            << KEY_ROTATE_CW << "]rotate CW [" << KEY_QUIT << "]quit: ";
  std::string line;
  if (!std::getline(std::cin, line)) return Action::Quit;
  if (line.empty()) return Action::None;
  switch (std::tolower(static_cast<unsigned char>(line.front()))) {
    case KEY_LEFT:       return Action::Left;
    case KEY_RIGHT:      return Action::Right;
    case KEY_DOWN:       return Action::Down;
    case KEY_ROTATE_CCW: return Action::RotateCCW;
    case KEY_ROTATE_CW:  return Action::RotateCW;
    case KEY_QUIT:       return Action::Quit;
    default:             return Action::None;
  }
}

bool tryMove(Game& g, const Config& config, int dRow, int dCol) {
  Piece moved = g.piece;
  moved.row += dRow;
  moved.col += dCol;
  if (collides(g, config, moved)) return false;
  g.piece = moved;
  return true;
}

// Using the player's input action, attempts to update the game state accordingly
// All cases of player actions are handled here
// For rotations, attempts wall kicks if the rotated piece collides
void update(Game& g, const Config& config, Action a, std::mt19937& rng) {
  switch (a) {
    case (Action::Quit)  : g.over = true; return;
    case (Action::Left)  : tryMove(g, config, NO_STEP, STEP_LEFT); break;
    case (Action::Right) : tryMove(g, config, NO_STEP, STEP_RIGHT); break;
    case (Action::Down)  :
    case (Action::None)  : break;
    case (Action::RotateCW)  :
    case (Action::RotateCCW) : {
      const Piece rotated = (a == Action::RotateCW) ? rotatedCW(g.piece) : rotatedCCW(g.piece);
      switch (collides(g, config, rotated)) {
        case false:
          g.piece = rotated;
          break;
        default:
          Piece kickRight = rotated; kickRight.col += 1;
          Piece kickLeft = rotated;  kickLeft.col -= 1;

          if (!collides(g, config, kickRight)) {
            g.piece = kickRight;
          } else if (!collides(g, config, kickLeft)) {
            g.piece = kickLeft;
          }
          break;
      }
      break;
    }
  }

  bool didMoveDown = tryMove(g, config, STEP_DOWN, NO_STEP);

  if (!didMoveDown) {
    lockPiece(g, config);
    
    int cleared = clearLines(g, config);
    g.lines += cleared;
    g.score += static_cast<long long>(cleared) * config.pointsPerLine * g.currentLevel;
    g.currentLevel = config.startingLevel + g.lines / config.linesPerLevel;
    
    spawnPiece(g, config, rng);
  }
}

void render(const Game& g, const Config& config) {
  assert(!g.board.empty());
  std::vector<std::string> view = g.board;
  forEachCell(g.piece, [&](int br, int bc) {
    if (br >= 0 && br < config.boardHeight && bc >= 0 && bc < config.boardWidth) view[idx(br)][idx(bc)] = PIECE_CELL;
  });

  std::string border = BORDER_CORNER + std::string(idx(config.boardWidth), BORDER_HORIZONTAL) + BORDER_CORNER + '\n';

  std::cout << '\n' << border;
  for (const std::string& row : view) std::cout << BORDER_VERTICAL << row << BORDER_VERTICAL << '\n';
  std::cout << border << "Score: " << g.score << "  Level: " << g.currentLevel << '\n';
}

}

int main() {
  Config config;
  loadConfiguration(config, CONFIG_FILE);

  Game game;
  std::random_device rd;
  std::mt19937 rng(rd());
  initGame(game, config, rng);

  std::cout << GAME_NAME << " - Your game is over when the stack fills or you enter '"
            << KEY_QUIT << "'.\n";

  const auto startTime = std::chrono::steady_clock::now();
  while (!game.over) {
    render(game, config);
    const Action action = readInput();
    update(game, config, action, rng);
  }

  std::cout << "Tetris is over! Final Score: " << game.score << '\n';
  writeResultsFile(game, config, RESULTS_FILE, startTime);
  return 0;
}