<div align="center">

# ⚫ Gomoku ⚪

**Five in a row, with captures.**

A 19×19 Gomoku game in C++17 and SFML, with the goal of building an AI that can beat human players.<br>
A 42 school project.

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.6.1-8CC445?logo=sfml&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Linux-FCC624?logo=linux&logoColor=black)
![Status](https://img.shields.io/badge/Status-in_development-orange)

[Features](#features) · [Rules](#rules) · [Quick start](#quick-start) · [How to play](#how-to-play) · [The AI](#the-ai) · [Roadmap](#roadmap)

<img src="docs/screenshots/game.png" alt="A game in progress, with Black having captured two stones" width="85%">

</div>

## Features

- **Two players** on the same computer
- **Captures**, with a live count for each side
- **Endgame captures**: a line of five that can be broken does not win straight away
- **Double-three detection** for Black
- **Four opening rules**: Standard, Pro, Swap and Swap2
- **Computer opponent** mode, with a placeholder AI for now (see [The AI](#the-ai))

<table>
  <tr>
    <td align="center" width="50%"><img src="docs/screenshots/swap2.png" alt="Swap2 opening with the Use Swap button available"><br><b>Swap2 opening</b></td>
    <td align="center" width="50%"><img src="docs/screenshots/win.png" alt="Black wins with five in a row"><br><b>Five in a row</b></td>
  </tr>
</table>

## Rules

Black plays first, then players take turns placing a stone on an intersection.

**You win by** lining up five or more stones in any direction, or by capturing ten of your opponent's stones.

### Captures

Trap exactly two enemy stones between two of yours to remove them:

```text
Before   ● ○ ○ ·
Play     ● ○ ○ ●
After    ● · · ●
```

### Endgame captures

Five in a row wins only if your opponent cannot break the line by capturing a pair from it. If they can, play continues. If they can and have already captured eight stones, they win instead.

### Double-threes

A free-three is a line of three that becomes an open four if it isn't blocked. Black cannot play a move that creates two at once.

### Opening rules

| Rule | Effect |
| --- | --- |
| **Standard** | No restrictions |
| **Pro** | Black's first stone goes in the centre, and Black's second must be outside the central 5×5 area |
| **Swap** | Colours can be swapped after move 3 |
| **Swap2** | Colours can be swapped after move 3 and again after move 5 |

Swapping is available in two-player mode only.

## Quick start

You need Linux (x86-64), `make` and a C++17 compiler. SFML 2.6.1 is included in the repository.

```sh
git clone https://github.com/JosepharDev/Gomoku.git
cd Gomoku/go

make CXXFLAGS="-std=c++17 -O2 -Wall -I../sfml/include" \
     LIBS="-L../sfml/lib -lsfml-graphics -lsfml-window -lsfml-system"

LD_LIBRARY_PATH=../sfml/lib ./Gomoku
```

The two overrides are needed because the makefile currently points to an absolute SFML path. Run the game from inside `go/` so that it can find its font.

| Make target | Action |
| --- | --- |
| `all` | Build the game |
| `clean` | Remove object files |
| `fclean` | Remove object files and the executable |
| `re` | Rebuild from scratch (needs the same overrides) |

## How to play

Click an intersection to place a stone. The panel on the right controls the game:

| Button | Action |
| --- | --- |
| **Restart** | Start a new game |
| **Suggest Move** | Play a move for the current player |
| **PvP / PvAI** | Switch between two players and playing the computer |
| **Opening Rule** | Change the opening rule, before the first move only |
| **Use Swap** | Swap colours, shown only when the opening rule allows it |

> [!NOTE]
> **PvAI** and **Suggest Move** use a placeholder that picks the first empty intersection. The real search is still to be built.

## The AI

The computer opponent is the next big step. The plan is a minimax search with alpha-beta pruning:

```mermaid
flowchart LR
    A["Current board"] --> B["Find moves<br/>near existing stones"]
    B --> C["Sort by<br/>quick score"]
    C --> D["Minimax with<br/>alpha-beta pruning"]
    D --> E["Score the<br/>final positions"]
    E --> F["Best move"]
```

It will plug into `AI::findBestMove` in [`go/AI.cpp`](go/AI.cpp), which both **PvAI** and **Suggest Move** already call.

## Project structure

```text
Gomoku/
├── go/                 # Main game
│   ├── Board.*         # Grid, captures, wins, double-threes
│   ├── Game.*          # Turns, modes, opening rules
│   ├── GameRender.*    # Board and side panel
│   ├── Button.*        # Clickable button
│   ├── AI.*            # Placeholder AI
│   └── main.cpp        # Window and event loop
└── sfml/               # SFML 2.6.1 headers and libraries
```

## Roadmap

- [x] Board, turns and two-player mode
- [x] Captures and endgame captures
- [x] Opening rules
- [ ] Minimax AI with alpha-beta pruning
- [ ] Search 10 levels deep in under half a second on average
- [ ] Show the AI's thinking time in the main game
- [ ] Apply the double-three rule to White, and allow double-threes made by a capture
- [ ] End the game when a breakable five is not broken on the next turn
- [ ] Use relative SFML paths in the makefile

## Credits

Built by JosepharDev, Youssef Yahya and Yassir El Massafi.

Graphics use [SFML](https://www.sfml-dev.org/), under the [zlib/png license](sfml/share/doc/SFML/license.md).
