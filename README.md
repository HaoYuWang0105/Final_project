# Snake Game (C + Raylib)

A classic Snake game written in C with Raylib for my final project.

## Controls
* **W / A / S / D**: Move the snake. Instant 180-degree turns are blocked so you don't accidentally run into yourself.
* **Goal**: Eat the red food to grow longer, and avoid hitting the walls or your own body.

## How It Works
* **No global variables**: I put all the game data (grid size, map pointer, snake position, length, direction, and `gameOver`) into one `GameState` struct.
* **Dynamic memory**: Used `malloc` to create the 20x20 map as a 1D array (`y * width + x`), and `free` + `NULL` at the end to avoid memory leaks or dangling pointers.
* **Map encoding & snake growth**: Inside the map array, `0` is empty space, `-1` is food, and positive numbers (`1, 2, 3...`) count down how many steps each body segment stays on screen before disappearing.
* **Movement timer**: Added a simple timer with `GetFrameTime()` so the snake moves 1 block every 0.3 seconds instead of zooming off the screen at 60 FPS.

## Progress
* [x] Centered 20x20 grid & dynamic memory setup
* [x] WASD controls with timer-based movement
* [x] Wall collision & Game Over screen
* [x] Random food spawning, snake growth & self-collision
* [ ] Score counter, high score save file & restart key