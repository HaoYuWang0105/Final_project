#include "raylib.h"
#include <stdlib.h>
#include <time.h>

#define screenWidth 1000
#define screenHeight 800 // set the width&height of game window

typedef struct
{
    int width;
    int height;
    int *map;
    int headX;
    int headY;
    int dirX;      // define the direction of the snake's movement to the right (1) or left (-1)
    int dirY;      // define the direction of the snake's movement to the down (1) or up (-1)
    int length;    // define the length of the snake's body
    bool gameOver; // define a boolean variable to indicate whether the game is over or not
} GameState;       // define a struct to hold the game state and snake's (X,Y) position

void SpawnFood(GameState *game)
{
    int x, y;
    do
    {
        x = rand() % game->width;  // randomly generate a X coordinate between (0,19)
        y = rand() % game->height; // randomly generate a Y coordinate between (0,19)
    } while ((x == game->headX && y == game->headY) || game->map[y * game->width + x] != 0);
    // check if the randomly generated coordinates are the same as the snake's head position or if the cell is already occupied by the snake's body (not equal to 0)

    game->map[y * game->width + x] = -1;
    // (-1) represents food on the map, the food won't spawn on snake's head or body
}

int main(void)
{
    InitWindow(screenWidth, screenHeight, "Snake Game!"); // set game window with game title
    SetTargetFPS(60);                                     // set game running at 60 frames per second

    GameState game;

    game.width = 20;
    game.height = 20; // set the width&height of the game map

    game.headX = game.width / 2;
    game.headY = game.height / 2; // set the snake's initial position to the center of the map

    game.map = (int *)malloc(game.width * game.height * sizeof(int)); // allocate memory for the game map
    for (int y = 0; y < game.height; y++)
    {
        for (int x = 0; x < game.width; x++)
        {
            game.map[y * game.width + x] = 0;
        }
    } // initialize the game map to all zeros (because it might be garbled text initially)

    int cellSize = 35;
    int offsetX = (screenWidth - game.width * cellSize) / 2;
    int offsetY = (screenHeight - game.height * cellSize) / 2; // calculate the offset to center the game map in the window

    game.dirX = 1;
    game.dirY = 0;         // set the initial snake's movement to the right (1,0)
    game.gameOver = false; // set the initial game state in progress (not over)

    game.length = 0; // set the initial length of the snake's body to 0 (only the head is present)

    float moveTimer = 0.0f;
    /* several seconds have elapsed (here AI told me to set 0.0f rather than 0.2f which
    allow player to move the snake after the game starts) */
    float moveInterval = 0.3f;
    // move 1 block every 0.3 seconds

    srand((unsigned int)time(NULL)); // use system time to initialize random number generator, ensuring different food positions each game start
    SpawnFood(&game);                // pass the address of game to spawn the first food

    while (!WindowShouldClose())
    {
        if (!game.gameOver)
        {

            // detect key presses to change the snake's direction and prevent the snake from moving in the opposite direction
            if (IsKeyPressed(KEY_W) && game.dirY != 1)
            {
                game.dirX = 0;
                game.dirY = -1;
            }
            if (IsKeyPressed(KEY_S) && game.dirY != -1)
            {
                game.dirX = 0;
                game.dirY = 1;
            }
            if (IsKeyPressed(KEY_A) && game.dirX != 1)
            {
                game.dirX = -1;
                game.dirY = 0;
            }
            if (IsKeyPressed(KEY_D) && game.dirX != -1)
            {
                game.dirX = 1;
                game.dirY = 0;
            }
            moveTimer += GetFrameTime();   // increment the move timer by the time elapsed since the last frame
            if (moveTimer >= moveInterval) // if the timer has reached the move interval(0.3s), update the snake's position
            {
                for (int i = 0; i < game.width * game.height; i++)
                {
                    if (game.map[i] > 0)
                    {
                        game.map[i]--; // count down the remaining steps for each body segment
                    }
                }

                if (game.length > 0)
                {
                    game.map[game.headY * game.width + game.headX] = game.length; // leave a body mark at the head's old position before moving
                }

                game.headX += game.dirX;
                game.headY += game.dirY;
                moveTimer = 0.0f;

                if (game.headX < 0 || game.headX >= game.width || game.headY < 0 || game.headY >= game.height)
                {
                    game.gameOver = true; // end the game when the snake hits the wall
                }
                else if (game.map[game.headY * game.width + game.headX] > 0)
                {
                    game.gameOver = true; // end the game when the snake runs into its own body
                }
                else if (game.map[game.headY * game.width + game.headX] == -1)
                {
                    game.length++; // increase the snake's body length by 1
                    for (int i = 0; i < game.width * game.height; i++)
                    {
                        if (game.map[i] > 0)
                        {
                            game.map[i]++; // keep the tail from shrinking for one turn so the snake grows
                        }
                    }
                    game.map[game.headY * game.width + game.headX] = 0; // mark the food cell as empty (0) after the snake eats it
                    SpawnFood(&game);                                   // spawn a new food after the snake's consumes the previous one
                }
            }
        }

        BeginDrawing(); // start drawing on the window

        ClearBackground(RAYWHITE); // clear window's background color to white

        for (int x = 0; x < game.width; x++)
        {
            for (int y = 0; y < game.height; y++)
            {
                if (game.map[y * game.width + x] == -1) // if the cell contains food, draw a red rectangle to represent it
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, RED);
                }
                else if (game.map[y * game.width + x] > 0) // if the cell contains part of the snake's body, draw a green rectangle to represent it
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, GREEN);
                }
                DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, DARKGRAY);
                // draw the grid lines for the game map
            }
        }

        // DrawText("Congrats ! You created your first window 676767 !", 190, 200, 25, BLACK);
        // print out text off the initial window
        for (int x = 0; x < game.width; x++)
        {
            for (int y = 0; y < game.height; y++)
            {
                DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, DARKGRAY);
                // draw the grid lines for the game map
            }
        }
        DrawRectangle(offsetX + game.headX * cellSize, offsetY + game.headY * cellSize, cellSize, cellSize, YELLOW);
        // draw the snake's head on the game map and make it yellow
        if (game.gameOver)
        {
            DrawText("GAME OVER!", 350, 375, 50, RED);
        }
        EndDrawing(); // end drawing on the window
    }
    free(game.map);
    game.map = NULL; // free memory allocated for the map and set pointer to NULL avoiding gangling pointer

    CloseWindow(); // close window
    return 0;
}
