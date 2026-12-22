<p align="center">
  <img src="./chess-banner.svg" alt="Chess — A game of precision. Built in C++." width="100%" />
</p>

<p align="center">
  <strong>A custom C++ chess engine. A Qt desktop experience. Your next move.</strong>
</p>

<p align="center">
  <code>C++17</code> &nbsp; <code>Qt 6</code> &nbsp; <code>CMake</code> &nbsp; <code>Stockfish / UCI</code>
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> &nbsp; · &nbsp;
  <a href="#on-the-board">Features</a> &nbsp; · &nbsp;
  <a href="#under-the-hood">Architecture</a> &nbsp; · &nbsp;
  <a href="./chessEngine/Readme.md">Engine docs ↗</a>
</p>

---

## On the board

Play a friend on the same screen or challenge Stockfish through a graphical interface. Underneath the board, a custom C++ engine manages the position, validates moves, and tracks the game.

| Play | Explore |
| :--- | :--- |
| **Local two-player** — share a board with a friend. | **Custom chess logic** — legal moves, check, checkmate, and stalemate. |
| **Play vs Stockfish** — choose your color and face the engine. | **Special moves** — castling, en passant, and promotion. |
| **Interactive Qt board** — select pieces with the mouse and see highlighted moves. | **Engine internals** — board state, move history, undo, and terminal gameplay. |
| **Game feedback** — status messages and optional move sounds. | **Console networking** — validated moves, turn enforcement, and resignation at any time. |

## Quick start

The build script supports **Fedora, Debian/Ubuntu, and Arch Linux**. Use repositories that provide Qt 6.4 or newer, such as Ubuntu 24.04+ or Debian 12+. Keep Arch up to date before installing packages.

```bash
git clone https://github.com/Patvakanyan/Chess.git
cd Chess
./build.sh
./build/appchessGui_2
```

Run the script as your normal user. It checks for dependencies and installs missing packages through your distribution’s package manager, asking for `sudo` only when installation is needed. Package installation and the Stockfish fallback download need an internet connection.

### Choose your game

**Two Players** starts a local game without launching Stockfish. **Play vs Stockfish** lets you select White or Black in Settings; Stockfish plays the opposite side and moves first if you choose Black. Your color appears at the bottom of the board.

Move sounds can be switched on or off in Settings before starting. Stockfish startup and move errors appear in the game status area.

### Requirements

| Component | Version / purpose |
| :--- | :--- |
| C++ compiler | C++17 support |
| Qt | 6.4+ with Widgets and Multimedia |
| CMake | 3.16+ |
| GNU Make | Required for the bundled Stockfish fallback |
| Stockfish | Optional on `PATH`; CMake downloads and builds it if absent |

<details>
<summary><strong>Build options, custom Qt, and manual compilation</strong></summary>

Preview missing dependencies, or install them separately:

```bash
./scripts/install-dependencies.sh --dry-run
./scripts/install-dependencies.sh
```

Use an existing Qt installation:

```bash
./build.sh --skip-deps -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
```

Set the build directory and parallel compilation jobs (defaults: `build` and `2`):

```bash
BUILD_DIR=build/release JOBS=4 ./build.sh -DCMAKE_BUILD_TYPE=Release
./build/release/appchessGui_2
```

Build manually once dependencies are installed:

```bash
cmake -S . -B build
cmake --build build
./build/appchessGui_2
```

</details>

## Under the hood

- [Chess Engine presentation (PowerPoint)](./docs/Chess_Engine_Final.pptx)
- [Chess app UML class diagram (PDF)](./docs/chess_app_class_diagram_updated.pdf)

[![UML class diagram of the Qt app and chess engine](./docs/chess_app_class_diagram.png)](./docs/chess_app_class_diagram_updated.pdf)

The Qt interface links to **`ChessCore`**, a static library containing the chess engine. A GUI controller connects user interactions to the engine, keeping Qt-specific code outside the engine implementation. Stockfish communicates through UCI.

```text
Qt desktop interface ──► GameController ──► ChessCore ──► Stockfish / UCI

Console client ◄──────► GameSession / ChessCore ◄──────► Console client
```

The console network tools are separate from the GUI. The server uses ChessCore to validate moves and determine game results, and monitors both players with `select()` so resignation and disconnects are handled regardless of turn.

```text
Chess/
├── chessEngine/        Engine, terminal application, and engine tests
├── src/                Qt views, controller, settings, and dialogs
├── client/             Console network client
├── server/             Game sessions, move validation, and network tests
├── network/            Shared network protocol
├── scripts/            Dependency installation
├── sound/              Bundled move audio
├── main.cpp            GUI entry point
├── CMakeLists.txt      Root build configuration
└── build.sh            Dependency setup and build
```

<details>
<summary><strong>Run the console client and server</strong></summary>

The root build creates both executables. From the repository root, start the server:

```bash
./build/server/chess_server
```

Open two more terminals and start one client in each:

```bash
./build/client/chess_client
```

Clients connect to `127.0.0.1:5555` by default. The first client plays White
and waits for the second client, which plays Black. Enter moves such as
`e2e4` when prompted, or `quit` to resign at any time, including during the
opponent's turn. Closing standard input also resigns once queued moves have
been sent. The server validates moves and confirms accepted moves to
both players. Illegal moves return an error so the same player can retry.
For promotion, add `q`, `r`, `b`, or `n`, for example `a7a8q`.

After assigning roles, the server broadcasts the initial `STATE:<FEN>`.
Each accepted move produces one `MOVE:<move>` for both clients, including its
sender. Clients apply the confirmed move once to their local chess game and
determine whose turn it is from that game. They do not apply outgoing requests.
The server sends no further FEN during normal play. After the final confirmed
move, it sends `GAME_OVER:<result>`; clients detect the terminal position locally
and wait for this result without prompting for another move.

To select an IPv4 address and port:

```bash
./build/client/chess_client 127.0.0.1 5555
```

To build the client independently:

```bash
cmake -S client -B client/build
cmake --build client/build
./client/build/chess_client
```

</details>

<details>
<summary><strong>Build and run the terminal engine</strong></summary>

From the repository root:

```bash
cd chessEngine
make
make run
```

The terminal workflow starts with the human playing White and Stockfish playing Black. For engine design and usage, see the [engine documentation](./chessEngine/Readme.md).

</details>

## Tests

After configuring and building the root CMake project, run the registered engine, protocol, promotion, game session, and client tests:

```bash
ctest --test-dir build --output-on-failure
```

<details>
<summary><strong>Engine tests and Valgrind</strong></summary>

From the repository root, run the engine tests independently:

```bash
cd chessEngine
make test
```

Run the terminal engine under Valgrind (requires Valgrind):

```bash
make makeval
```

</details>

---

<p align="center">
  Built by <a href="https://github.com/Patvakanyan"><strong>Alen Patvakanyan</strong></a><br />
  <sub>From the first pawn move to the final checkmate.</sub>
</p>
