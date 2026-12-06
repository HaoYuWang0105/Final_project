# Snake Game (C + Raylib)

A classic Snake game written in C with Raylib for my final project.

## Controls
* **W / A / S / D**: Move the snake. Instant 180-degree turns are blocked so you don't accidentally run into yourself.
* **Goal**: Stay inside the 20x20 grid and avoid hitting the walls.

## How It Works
* **No global variables**: Put all the game data (grid size, map pointer, snake position, direction, and `gameOver`) into one `GameState` struct.
* **Dynamic memory**: Used `malloc` to create the 20x20 map as a 1D array (`y * width + x`), and `free` + `NULL` at the end to avoid memory leaks or dangling pointers.
* **Movement timer**: Added a simple timer with `GetFrameTime()` so the snake moves 1 block every 0.3 seconds instead of zooming off the screen at 60 FPS.

## Progress
* [x] Centered 20x20 grid & dynamic memory setup
* [x] WASD controls with timer-based movement
* [x] Wall collision & Game Over screen
* [ ] Random food spawning & snake growth
* [ ] Self-collision, score counter & restart key