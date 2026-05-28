# Chess Engine

A fully playable chess game written in **C++17** with a graphical interface powered by **SDL2**. Features a built-in AI opponent using minimax search with alpha-beta pruning, an evaluation bar, a start menu, and move highlighting — all inspired by chess.com's UI.

---

## Features

- **Graphical board** rendered with SDL2 — classic brown/cream squares with rank/file labels
- **Start menu** — choose *vs Computer* or *2 Players*, and pick your colour (White or Black)
- **AI opponent** — minimax search with:
  - Alpha-beta pruning
  - Iterative deepening (depth 5)
  - Quiescence search to avoid horizon-effect blunders
  - Transposition table (up to 500,000 entries)
  - MVV-LVA move ordering
  - Piece-count adaptive depth (protects opening performance)
  - 1-second minimum move delay so the AI feels natural
- **Evaluation bar** — 20 px vertical bar on the left that fills white/black proportionally to the current board score (capped at ±10 pawns)
- **Last-move highlight** — chess.com-style yellow glow on the from/to squares of the most recent move
- **Legal-move dots** — click a piece to see every legal destination
- **Check highlight** — king square turns red when in check
- **Castling** — both kingside and queenside, with all legality checks
- **En passant**
- **Pawn promotion** — interactive piece-picker overlay (Q / R / B / N)
- **Checkmate & stalemate detection** with an end-screen overlay
- **Threaded AI** — search runs on a background thread so the UI stays responsive

---

## Screenshots

| Start Menu | In-Game |
|---|---|
| Mode & colour selector | Eval bar, last-move highlight, legal-move dots |

---

## Requirements

| Dependency | Install (macOS / Homebrew) |
|---|---|
| CMake ≥ 3.16 | `brew install cmake` |
| SDL2 | `brew install sdl2` |
| SDL2_image | `brew install sdl2_image` |
| SDL2_ttf | `brew install sdl2_ttf` |

A C++17-capable compiler is required (`clang++` on macOS, `g++` on Linux).

---

## Building

```bash
# Clone the repository
git clone https://github.com/ranayash24/Chess_Engine.git
cd Chess_Engine

# Configure (first time only)
cmake -B build

# Build
cmake --build build -j$(nproc 2>/dev/null || sysctl -n hw.logicalcpu)
```

The compiled binary lands at `build/chess`.

---

## Running

```bash
cd build
./chess
```

> **Note:** the binary must be run from inside `build/` so that the relative `assets/pieces/` path resolves correctly. CMake's post-build step copies piece images there automatically.

---

## Controls

| Action | Input |
|---|---|
| Select a piece | Left-click |
| Move the selected piece | Left-click on a highlighted square |
| Deselect | Left-click the same square again |
| Choose promotion piece | Left-click one of the four icons in the overlay |
| Quit | Close the window |

---

## Project Structure

```
Chess_Engine/
├── CMakeLists.txt
└── src/
    ├── constants.h           # Window size, piece encoding, colour sentinels
    ├── main.cpp              # App entry point: menu loop, game loop, AI threading
    ├── engine/
    │   ├── evaluator.h/.cpp  # Static board evaluation with piece-square tables
    │   └── search.h/.cpp     # Iterative-deepening minimax, alpha-beta, quiescence, TT
    ├── game/
    │   ├── board.h/.cpp      # Board state, apply_move, make_move/undo_move
    │   └── move_generator.h/.cpp  # Legal move generation, check/checkmate/stalemate
    └── ui/
        ├── renderer.h/.cpp   # All SDL2 drawing: board, pieces, eval bar, menus, overlays
        └── input_handler.h/.cpp   # Mouse-click → board square mapping
```

---

## How the AI Works

1. **Iterative deepening** — searches depth 1, 2, … up to the configured depth (currently **5**), keeping the best move found at each depth so a time cutout never leaves the engine move-less.
2. **Alpha-beta pruning** — prunes branches that cannot influence the final decision, dramatically reducing the search tree.
3. **Transposition table** — caches previously evaluated positions (keyed by board state + depth + side-to-move) to avoid re-searching the same positions.
4. **Quiescence search** — at the leaf nodes, continues searching captures only until a "quiet" position is reached, preventing the engine from stopping mid-exchange.
5. **MVV-LVA ordering** — sorts captures by (victim value − attacker value) so the most promising captures are searched first, maximising pruning efficiency.
6. **Evaluation** — material balance plus piece-square table bonuses (standard tables for P / N / B / R / Q / K).

---

## Piece Encoding

| Value | Piece |
|---|---|
| +1 … +6 | White Pawn → King |
| -1 … -6 | Black Pawn → King |
| 0 | Empty |

---

## Tech Stack

- **Language:** C++17
- **Graphics:** SDL2, SDL2_image, SDL2_ttf
- **Build system:** CMake
- **Platform:** macOS (tested), Linux (supported)

---

## License

MIT — feel free to use, modify, and distribute.
