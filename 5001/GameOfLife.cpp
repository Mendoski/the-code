// Game of Life using FTXUI

#include <ftxui/ftxui.hpp>
#include <array>
#include <cassert>
#include <chrono>
#include <format>
#include <thread>
#include <vector>

// Aliases
using HirezClock = std::chrono::high_resolution_clock;
using TimePoint = std::chrono::time_point<HirezClock>;

// Constants
using namespace std::literals;
constexpr int kGridWidth = 40;  // Text cells are commonly twice as tall as wide
constexpr int kGridHeight = 20; // So this makes the board appear square
constexpr int kMaxFrameCount = 1000;
constexpr double kFramesPerSecond = 60.0;
constexpr double kFrameTargetMs = 1000.0 / kFramesPerSecond;
constexpr std::chrono::milliseconds kCpuYieldTime = std::chrono::milliseconds{1};
const std::string kGameTitle = "Conway's Game of Life"s;

// Each pattern is a list of offsets from an anchor position.
// Pass patterns to PlacePattern() to stamp onto the grid.
struct Offset { int dx; int dy; };
constexpr std::array<Offset, 5> kGlider    {{ { 1, 0 }, { 2, 1 }, { 0, 2 }, { 1, 2 }, { 2, 2 } }};
constexpr std::array<Offset, 3> kBlinker   {{ { 0, 0 }, { 1, 0 }, { 2, 0 }                     }};
constexpr std::array<Offset, 5> kRPentomino{{ { 1, 0 }, { 2, 0 }, { 0, 1 }, { 1, 1 }, { 1, 2 } }};

enum class PixelType
{
  Text,   // Canvas::DrawCell* or DrawText*
  Block,  // Canvas::DrawBlock*
  Point   // Canvas::DrawPoint*
};
constexpr PixelType kPixelType = PixelType::Text; // Change to try different pixels

struct XY { int x; int y; };
constexpr std::array<XY, 3> kCanvasMultipliers =
{{        // See: https://arthursonzogni.github.io/FTXUI/canvas_8hpp_source.html
  {2,4},  // PixelType::Text: coarsest resolution, large pixels
  {2,2},  // PixelType::Block: medium resolution
  {1,1}   // PixelType::Point: highest resolution, small pixels
}};

// Utility functions
static double GetElapsedMs(TimePoint start)
{
  return std::chrono::duration<double, std::milli>(HirezClock::now() - start).count();
}

static constexpr XY GetCanvasMultiplier(PixelType pixelType)
{
  return kCanvasMultipliers[static_cast<int>(pixelType)];
}

//-----------------------------------------------------------------------------
// Grid
// 
// A fixed-size 2D grid of cells, each either alive or dead. Wraps at its edges 
// (toroidal topology) so cells near boundary see neighbors on the opposite side.

class Grid
{
public:
  Grid(int width, int height)
    : cells_(height, std::vector<bool>(width)) // all cells false
  {}

  int GetWidth()  const { return static_cast<int>(cells_.front().size()); }
  int GetHeight() const { return static_cast<int>(cells_.size()); }

  bool IsAlive(int x, int y) const
  {
    assert(x >= 0 && x < GetWidth());
    assert(y >= 0 && y < GetHeight());
    return cells_[y][x];
  }

  void SetAlive(int x, int y, bool alive)
  {
    assert(x >= 0 && x < GetWidth());
    assert(y >= 0 && y < GetHeight());
    cells_[y][x] = alive;
  }

  template<typename Range> // range of Offset values
  void PlacePattern(const Range& pattern, int x, int y)
  {
    for (const auto& [dx, dy] : pattern) // structured binding
      SetAlive(x + dx, y + dy, true);
  }

  int GetNeighborCount(int x, int y) const
  {
    int count = 0;
    for (int dy = -1; dy <= 1; ++dy)
    {
      for (int dx = -1; dx <= 1; ++dx)
      {
        if (dx == 0 && dy == 0)
          continue;   // skip the cell itself

        // Wrap around edges using modular arithmetic
        const int nx = (x + dx + GetWidth()) % GetWidth();
        const int ny = (y + dy + GetHeight()) % GetHeight();
        if (cells_[ny][nx])
          ++count;
      }
    }
    return count;
  }

  // Apply Conway's rules; return next generation as new Grid
  Grid GetNextGeneration() const
  {
    Grid nextGrid(GetWidth(), GetHeight());
    for (int y = 0; y < GetHeight(); ++y)
    {
      for (int x = 0; x < GetWidth(); ++x)
      {
        const int  neighborCount = GetNeighborCount(x, y);
        const bool isAlive = cells_[y][x];

        bool nextState = false; // most cells die or remain dead
        if (isAlive && (neighborCount == 2 || neighborCount == 3))
          nextState = true;     // live cell with 2 or 3 neighbors survives
        if (!isAlive && neighborCount == 3)
          nextState = true;     // dead cell with 3 neighbors becomes alive
        nextGrid.cells_[y][x] = nextState;
      }
    }
    return nextGrid;
  }

private:
  std::vector<std::vector<bool>> cells_;
};

//-----------------------------------------------------------------------------
// Rendering

void RenderPixel(ftxui::Canvas& c, int x, int y)
{
  using namespace ftxui;
  Cell cell; // for DrawCell
  cell.character = "█";
  cell.foreground_color = Color::Green;
  const XY m = GetCanvasMultiplier(kPixelType);

  switch (kPixelType)
  {
    using enum PixelType;
    case Text:  c.DrawCell (x * m.x, y * m.y, cell); break;
    case Block: c.DrawBlock(x * m.x, y * m.y, true, Color::Green); break;
    case Point: c.DrawPoint(x * m.x, y * m.y, true, Color::Green); break;
  }
}

ftxui::Element RenderScene(const Grid& grid, int generation)
{
  const XY m = GetCanvasMultiplier(kPixelType);
  auto canvas = ftxui::Canvas(grid.GetWidth() * m.x, grid.GetHeight() * m.y);
  for (int y = 0; y < grid.GetHeight(); ++y)
    for (int x = 0; x < grid.GetWidth(); ++x)
      if (grid.IsAlive(x, y))
        RenderPixel(canvas, x, y);

  // Container of vertical elements: title, generation, grid canvas
  return ftxui::vbox({
    ftxui::text(kGameTitle) | ftxui::bold | ftxui::center,
    ftxui::text(std::format("Generation: {}   Q: quit", generation)) | ftxui::center,
    ftxui::canvas(std::move(canvas)) | ftxui::border,
    });
}

//-----------------------------------------------------------------------------
// Input

void InitEventHandling(ftxui::ScreenInteractive& app, ftxui::Component& component)
{
  auto onEvent = [&app](ftxui::Event event)
  {
    if (event.is_character()) // Handle characters
    {
      const std::string& ch = event.character();
      switch (ch[0])
      {
        case 'q':
        case 'Q': app.Exit(); return true; // event handled
      }
    }
    // Event list: https://arthursonzogni.com/FTXUI/doc/structftxui_1_1Event.html
    if (event == ftxui::Event::Escape)
    {
      app.Exit(); return true;
    }
    return false; // let all other events through
  };
  component = ftxui::CatchEvent(component, onEvent);
}

//-----------------------------------------------------------------------------
// Main

int main()
{
  Grid grid(kGridWidth, kGridHeight); // set up and populate grid
  grid.PlacePattern(kGlider, 2, 2);
  grid.PlacePattern(kGlider, 20, 2);
  grid.PlacePattern(kBlinker, 10, 10);
  grid.PlacePattern(kRPentomino, 30, 5);
  grid.PlacePattern(kRPentomino, 10, 15);

  int generation = 0; // Establish ftxui renderer and event handling
  auto renderFn = [&grid, &generation]() { return RenderScene(grid, generation); };
  auto component = ftxui::Renderer(renderFn);
  auto app = ftxui::ScreenInteractive::FitComponent();
  InitEventHandling(app, component);

  // Game loop
  TimePoint lastTime = HirezClock::now();
  ftxui::Loop loop(&app, component);
  while (!loop.HasQuitted() && generation < kMaxFrameCount)
  {
    loop.RunOnce(); // process input and redraw
    if (GetElapsedMs(lastTime) >= kFrameTargetMs)
    {
      // Advance simulation when frame duration has elapsed
      lastTime = HirezClock::now();
      grid = grid.GetNextGeneration();
      generation++;
    }
    else
    {
      // reduce CPU usage with small yield time
      std::this_thread::sleep_for(kCpuYieldTime);
    }
  }
}

//=============================================================================