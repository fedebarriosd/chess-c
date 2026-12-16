# Chess

A complete two-player chess game written in C11 with [raylib](https://www.raylib.com/), built on a small, fast and fully tested bitboard rules engine.

[Leer en español](README.es.md)

![Chess screenshot](docs/screenshot.png)

## Features

- **Full rules**: castling, en passant, promotion (with a picker), check, checkmate, stalemate, insufficient material, fifty-move rule and threefold repetition.
- **Polished interface**: click-to-move and drag-and-drop, legal-move hints, last-move and check highlighting, animated moves (including castling), board coordinates, sound effects, resizable window and a board you can flip.
- **Game panel**: side to move, check and result status, captured material with the material balance, and a scrolling move list in standard algebraic notation.
- **Take-backs**: undo as many moves as you like.
- **FEN support**: copy the current position to the clipboard or paste one to start from it.
- **Fast engine**: legal move generation using bitboards and ray attacks, validated against published perft results (about 100 million nodes per second on a recent laptop).
- **Clean separation**: the rules engine (`src/core`) has no graphics dependency and is covered by automated tests.

## Building

Requirements: a C11 compiler and [CMake](https://cmake.org/) 3.16 or newer. If raylib 5.5+ is not installed, CMake downloads and builds it for you (set `-DCHESS_FETCH_RAYLIB=OFF` to disable this).

```bash
git clone https://github.com/Fedebarriosd/chess-c.git
cd chess-c
cmake -B build
cmake --build build -j
./build/chess
```

The executable looks for its `assets/` folder next to itself, so it can be launched from anywhere.

<details>
<summary>Platform notes</summary>

**Linux**: when raylib is downloaded rather than installed, its build needs the usual X11/OpenGL development headers. On Debian/Ubuntu:

```bash
sudo apt install build-essential cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev \
    libgl1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

On Arch, `sudo pacman -S --needed cmake gcc raylib` is enough.

**macOS**: `brew install cmake raylib`, then build as above.

**Windows**: use Visual Studio (with the "Desktop development with C++" workload) or MSYS2/MinGW and run the same CMake commands. With MSVC the executable ends up in `build\Release\`.

</details>

### Installing

```bash
cmake --install build --prefix ~/.local
```

### Build options

| Option | Default | Description |
| --- | --- | --- |
| `CHESS_BUILD_APP` | `ON` | Build the graphical application (needs raylib) |
| `CHESS_BUILD_TESTS` | `ON` | Build the test suite |
| `CHESS_BUILD_TOOLS` | `ON` | Build the `chess-perft` command line tool |
| `CHESS_FETCH_RAYLIB` | `ON` | Download raylib when it is not installed |
| `CHESS_SANITIZE` | `OFF` | Enable AddressSanitizer and UBSan |

## Controls

| Input | Action |
| --- | --- |
| Left click / drag | Select a piece, then click or drop it on a highlighted square |
| Right click, `Esc` | Cancel the selection |
| `Q` `R` `B` `N` | Choose the promotion piece (or click it) |
| `U`, `Backspace`, `←` | Undo the last move |
| `N` | New game (press twice while a game is in progress) |
| `F` | Flip the board |
| `Ctrl+C` / `Ctrl+V` | Copy the current position as FEN / start from a FEN on the clipboard |
| `F3` | Toggle the debug overlay (FPS, FEN) |

A position can also be given on the command line: `chess --fen "<FEN>"`.

## Tests and tools

```bash
ctest --test-dir build --output-on-failure
```

The suite checks the move generator against known perft node counts (start position, Kiwipete and four other standard test positions), plus FEN parsing, notation and the end-of-game rules.

`chess-perft` counts nodes for any position, which is handy when debugging the move generator:

```bash
./build/chess-perft 6                                      # start position, depth 6
./build/chess-perft --divide --fen "<FEN>" 4               # per-move breakdown
```

## Project layout

```
src/core/    Rules engine: bitboards, attack tables, move generation, FEN, SAN, game state
src/app/     raylib application: input handling (app.c), drawing (view.c), assets
tests/       Engine tests (perft, rules)
tools/       chess-perft command line tool
assets/      Piece images, sound effects and fonts
```

## Notes on the rules

Fifty-move and threefold-repetition draws are applied automatically (in official play they are claimed by a player, or applied at 75 moves and fivefold repetition). The game has no clock and no computer opponent.

## Credits

Written by **Fede Barrios** ([@fedebarriosd](https://github.com/fedebarriosd)). Piece artwork, the Inter typeface and raylib are third-party; see [CREDITS.md](CREDITS.md) for authors and licenses.

## License

Distributed under the **GNU Affero General Public License v3.0**. See [LICENSE](LICENSE).
