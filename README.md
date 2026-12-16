# Board-Games (CS213 Assignment 3)

A modular C++17 Board Game Suite built on top of the `bgf` (`BoardGame_Framework.h`) object-oriented framework, featuring **14 Tic-Tac-Toe variants** (the framework X-O example, 8 individual games, and 5 group games), **Smart AI opponents** for every game, and a **native Win32 double-buffered GDI GUI**.

---

## Architecture Overview

Every game extends the core abstractions in `BoardGame_Framework.h` without modifying a single line of the framework (Open/Closed Principle):

- **`bgf::Board<T>`** — Encapsulates board state, move validation (`update_board`), win/lose/draw conditions, `clone()`, `undo_move()`, `get_valid_moves()`, and `get_display_matrix()`.
- **`bgf::Player<T>` / `bgf::RandomPlayer<T>`** — Represents Human, Random Computer, and Smart AI players (`choose_move()`).
- **`bgf::UI<T>` / `bgf::ConsoleUI<T>`** — Separates terminal I/O from game logic.
- **`bgf::GameEngine<T>`** — Drives turn management and game-over detection across both blocking console loops (`run()`) and event-driven GUI clicks (`submit_move()` + `step_ai()`).

---

## Included Games

| # | Game | Category | Board / Mechanics | Files | Smart AI Class |
|---|------|----------|-------------------|-------|----------------|
| 0 | **X-O Tic-Tac-Toe** | Framework Example | 3×3 standard | `XO_Game.h` / `.cpp` | `XOMinimaxPlayer` |
| 1 | **SUS** | Individual | 3×3, `S` vs `U`, score `S-U-S` sequences | `G1-SUS.h` / `.cpp` | `SUS_SmartPlayer` |
| 2 | **Four-in-a-Row** | Individual | 6×7 gravity column drop | `G2-Four-in-a-row.h` / `.cpp` | `FourInARow_SmartPlayer` |
| 3 | **5×5 Tic-Tac-Toe** | Individual | 5×5, 24 moves, most 3-in-a-row wins | `G3_5x5_tic_tac_toe.h` / `.cpp` | `G3_5x5_SmartPlayer` |
| 4 | **Word Tic-Tac-Toe** | Individual | 3×3, letters `A–Z`, `dic.txt` lookup | `G4_word_tic_tac_toe.h` / `.cpp` | `G4_Word_SmartPlayer` |
| 5 | **Misère Tic-Tac-Toe** | Individual | 3×3, completing 3-in-a-row loses | `Misere_TicTacToe.h` / `.cpp` | `MisereSmartPlayer` |
| 6 | **Diamond Tic-Tac-Toe** | Individual | 5×5 diamond, line of 3 + line of 4 | `Diamond_TicTacToe.h` / `.cpp` | `DiamondSmartPlayer` |
| 7 | **4×4 Tic-Tac-Toe** | Individual | 4×4 adjacent token sliding | `G7_4_x_4_Tic_Tac_Toe.h` / `.cpp` | `FourByFourSmartPlayer` |
| 8 | **Pyramid Tic-Tac-Toe** | Individual | 1-3-5 pyramid grid | `G8_Pyramid_Tic_Tac_Toe.h` / `.cpp` | `PyramidSmartPlayer` |
| 9 | **Numerical Tic-Tac-Toe** | Group | 3×3 `Board<int>`, odd vs even, sum = 15 | `NumericalBoard.h` / `.cpp`, `NumericalUI.h` / `.cpp` | `NumericalSmartPlayer` |
| 10 | **Obstacles Tic-Tac-Toe** | Group | 6×6, random `#` obstacles every round | `G10_Obstacles_Tic_Tac_Toe.h` / `.cpp` | `ObstaclesSmartPlayer` |
| 11 | **Infinity Tic-Tac-Toe** | Group | 3×3, oldest mark vanishes after 6 moves | `G11-InfinityTTT.h` / `.cpp` | `InfinityTTT_SmartPlayer` |
| 12 | **Ultimate Tic-Tac-Toe** | Group | 9×9 meta-grid of 3×3 sub-boards | `G12-UltimateTTT.h` / `.cpp` | `UltimateTTT_SmartPlayer` |
| 13 | **Memory Tic-Tac-Toe** | Group | 3×3 hidden marks revealed at end | `Memory_TicTacToe.h` / `.cpp` | `MemorySmartPlayer` |

---

## Features

- **Unified Windows GUI (`BoardGames_GUI.cpp`):**
  - Zero external dependencies (pure Win32 API + double-buffered GDI).
  - Supports **Human**, **Random Computer**, and **Smart AI** for both Player 1 and Player 2 in all 14 games.
  - Game-specific boards and controls: shaped grids for Diamond & Pyramid, 2-click piece highlighting for 4×4, number selector tray for Numerical, `A–Z` tray & keyboard input for Word, live score display for SUS, and framed target sub-boards for Ultimate Tic-Tac-Toe.
- **Smart AI Players:**
  - Uses Minimax with Alpha-Beta pruning on cloned board states (`clone()` / `undo_move()`), with exact search on small boards and depth-limited heuristic search on larger or cyclic boards.

---

## How to Build & Run (Windows)

> **Important:** Run from inside the folder containing `dic.txt` so **Word Tic-Tac-Toe** loads the full 3-letter dictionary.

### Option 1: PowerShell / VS Code (`g++` MinGW / MSYS2)

```powershell
g++ -std=c++17 -O2 BoardGames_GUI.cpp XO_Game.cpp G1-SUS.cpp G2-Four-in-a-row.cpp G3_5x5_tic_tac_toe.cpp G4_word_tic_tac_toe.cpp Misere_TicTacToe.cpp Diamond_TicTacToe.cpp G7_4_x_4_Tic_Tac_Toe.cpp G8_Pyramid_Tic_Tac_Toe.cpp NumericalBoard.cpp NumericalUI.cpp G10_Obstacles_Tic_Tac_Toe.cpp G11-InfinityTTT.cpp G12-UltimateTTT.cpp Memory_TicTacToe.cpp -lgdi32 -mwindows -o "$env:TEMP\BoardGamesGUI.exe"; if ($?) { & "$env:TEMP\BoardGamesGUI.exe" }
```

### Option 2: Command Prompt (`cmd.exe` with `g++`)

```bat
g++ -std=c++17 -O2 BoardGames_GUI.cpp XO_Game.cpp G1-SUS.cpp G2-Four-in-a-row.cpp G3_5x5_tic_tac_toe.cpp G4_word_tic_tac_toe.cpp Misere_TicTacToe.cpp Diamond_TicTacToe.cpp G7_4_x_4_Tic_Tac_Toe.cpp G8_Pyramid_Tic_Tac_Toe.cpp NumericalBoard.cpp NumericalUI.cpp G10_Obstacles_Tic_Tac_Toe.cpp G11-InfinityTTT.cpp G12-UltimateTTT.cpp Memory_TicTacToe.cpp -lgdi32 -mwindows -o "%TEMP%\BoardGamesGUI.exe" && start "" "%TEMP%\BoardGamesGUI.exe"
```

### Option 3: Visual Studio (`cl.exe` / IDE)

- **Developer PowerShell for VS:**
  ```powershell
  cl /std:c++17 /EHsc /O2 BoardGames_GUI.cpp XO_Game.cpp G1-SUS.cpp G2-Four-in-a-row.cpp G3_5x5_tic_tac_toe.cpp G4_word_tic_tac_toe.cpp Misere_TicTacToe.cpp Diamond_TicTacToe.cpp G7_4_x_4_Tic_Tac_Toe.cpp G8_Pyramid_Tic_Tac_Toe.cpp NumericalBoard.cpp NumericalUI.cpp G10_Obstacles_Tic_Tac_Toe.cpp G11-InfinityTTT.cpp G12-UltimateTTT.cpp Memory_TicTacToe.cpp user32.lib gdi32.lib /Fe:"$env:TEMP\BoardGamesGUI.exe" /link /SUBSYSTEM:WINDOWS; if ($?) { & "$env:TEMP\BoardGamesGUI.exe" }
  ```
- **Visual Studio IDE:** Create a **Windows Desktop Application**, add all `.h` and `.cpp` files, and exclude `menu.cpp`, `XO-Windows.cpp`, and `*_test_main.cpp` from the build.

### Console Menu (`menu.cpp`)

To run the Part 1 console menu (`Numerical` and `Memory` Tic-Tac-Toe):

```powershell
g++ -std=c++17 menu.cpp Memory_TicTacToe.cpp NumericalBoard.cpp NumericalUI.cpp -o "$env:TEMP\BoardGamesCLI.exe"; if ($?) { & "$env:TEMP\BoardGamesCLI.exe" }
```
