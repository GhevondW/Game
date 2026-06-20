# Match 3

A small match-3 game written in C++ with [SFML](https://www.sfml-dev.org/).
Swap neighbouring figures to line up three or more, create boosters, and clear
the level's colour goals before you run out of moves.

![preview](doc/resources/preview.jpg)

## Features

- Swap, match, drop and cascade gameplay with delta-time animations
- Boosters: line bombs (match 4) and a radial bomb (2×2 square), with explosion effects
- Objectives + move counter; win / lose detection
- Start menu (Play / How to Play / Quit) and a game-over screen (Play Again / Main Menu)
- JSON-driven config (`resources/config.json`) and assets (`resources/res.json`)

## Build

Requires CMake ≥ 3.16 and a C++14 compiler. SFML is used if installed;
otherwise CMake fetches and builds **SFML 2.6.1** automatically (needs network
on first configure).

```sh
cmake -S . -B build
cmake --build build -j
```

## Run

Run the executable from the directory that contains it — resources are copied
next to the binary on every build:

```sh
cd build && ./Match3Game          # single-config (Make/Ninja)
# multi-config (Xcode/VS): build/Debug/Match3Game, build/Release/Match3Game, ...
```

**Controls:** left-click two neighbours to swap • right-click a booster to detonate.

## Configuration

`resources/config.json` defines board size, move count, figure colours and the
objectives. `resources/res.json` maps figure/tile codes to images.

## Layout

```
src/
  GameController.*      app loop + Menu/Playing/GameOver states
  Board.*              board, matching, cascade pipeline
  AnimationController.* / AnimationCommand.* / Easing.h   animations
  Effects.h            booster explosion effect
  ScoreManager.*       objectives, moves, win/lose
  Models/              Element, Tile, Kernel (match shapes)
  DataProviders/       JSON config + resource loading
  UI/                  Button, Menu, GameOverScreen
resources/             images, font, config + resource JSON
```
