# Tetris - Build & Run Guide

## Prerequisites
- **C++23 compiler** (MSVC on Windows)
- **CMake 3.16+**
- **Large terminal window** (the game will tell you if it's too small)

## Quick Start

### Step 1: Configure the Build
```bash
cmake -B build -S .
```
This creates a `build` folder and sets up the project. CMake will automatically download FTXUI.

### Step 2: Build the Game
```bash
cmake --build build --config Release
```
This compiles the Tetris executable. The binary will be in `build\Release\` on Windows.

### Step 3: Run the Game
```bash
.\build\Release\Tetris.exe
```
Or simply navigate to the build folder and double-click `Tetris.exe`.

## Configuration (Optional)
Place `Mendoza-Justin-Tetris-Config.txt` in the **same directory where you run the executable**.

Example configuration:
```
BoardWidth=10
BoardHeight=20
StartingLevel=1
```

If the file is missing or has bad values, the game uses defaults.

## Output Files
After playing, the game generates:
- **Tetris-Leaderboard.txt** - Top 10 scores
- **Tetris-Results.txt** - Game results

## Troubleshooting

| Issue | Solution |
|-------|----------|
| "Terminal too small" | Resize your terminal window larger |
| Build fails | Make sure you have C++23 support and CMake 3.16+ |
| FTXUI errors | Delete `build/` folder and rebuild |

## Full Build (with Tests)
```bash
cmake -B build -S . -DTETRIS_BUILD_TESTS=ON
cmake --build build --config Release
.\build\Release\TetrisTests.exe
```
