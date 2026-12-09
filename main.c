#include "raylib.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

#define screenWidth 1000
#define screenHeight 800 // set the width&height of game window

typedef enum
{
    STATE_TITLE,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_WIN
} GameScreen; // manage all game screens cleanly

typedef struct
{
    int width;
    int height;
    int *map;
    int headX;
    int headY;
    int dirX;           // define the direction of the snake's movement to the right (1) or left (-1)
    int dirY;           // define the direction of the snake's movement to the down (1) or up (-1)
    int length;         // define the length of the snake's body
    int score;          // track the player's current score
    int highScore;      // track the player's highest score achieved during the game
    float moveInterval; // time in seconds between each move (gets smaller as the snake speeds up)
    GameScreen state;   // track current screen (title, playing, paused, gameover, win)
    bool dirChanged;    // lock direction input until the snake actually moves one step
} GameState;            // define a struct to hold the game state and snake's (X,Y) position

int LoadHighScore(void) // read the saved high score from file
{
    FILE *file = fopen("highscore.txt", "r");
    if (file == NULL) // if the file doesn't exist yet, start from 0
    {
        return 0;
    }
    int savedScore = 0;
    fscanf(file, "%d", &savedScore);
    fclose(file);
    return savedScore;
}

void SaveHighScore(int score) // save the new high score to file
{
    FILE *file = fopen("highscore.txt", "w");
    if (file != NULL)
    {
        fprintf(file, "%d", score);
        fclose(file);
    }
}

bool SpawnFood(GameState *game) // spawn food, return false if no empty cell is left (win!)
{
    // check if there is any empty cell left on the map
    bool hasEmpty = false;
    for (int y = 0; y < game->height; y++)
    {
        for (int x = 0; x < game->width; x++)
        {
            if (!(x == game->headX && y == game->headY) && game->map[y * game->width + x] == 0)
            {
                hasEmpty = true;
                break;
            }
        }
        if (hasEmpty)
            break;
    }

    if (!hasEmpty)
    {
        return false; // no empty cell left, player wins
    }

    int x, y;
    do
    {
        x = rand() % game->width;  // randomly generate a X coordinate
        y = rand() % game->height; // randomly generate a Y coordinate
    } while ((x == game->headX && y == game->headY) || game->map[y * game->width + x] != 0);
    // check if the randomly generated coordinates are the same as the snake's head position or if the cell is already occupied

    game->map[y * game->width + x] = -1;
    // (-1) represents food on the map, the food won't spawn on snake's head, body, or obstacles

    return true; // food spawned successfully
}

void SpawnObstacles(GameState *game) // spawn random obstacles (-2) based on map size
{
    int count = game->width / 3;
    for (int i = 0; i < count; i++)
    {
        int x, y;
        do
        {
            x = rand() % game->width;
            y = rand() % game->height;
        } while ((y == game->headY && x >= game->headX) || game->map[y * game->width + x] != 0);
        // avoid the snake's head, the path right in front of it, and any occupied cell

        game->map[y * game->width + x] = -2; // (-2) represents an obstacle
    }
}

void ResetGame(GameState *game) // reset the game state to initial
{
    for (int i = 0; i < game->width * game->height; i++)
    {
        game->map[i] = 0; // clear the entire map to empty space
    }

    game->headX = game->width / 2;
    game->headY = game->height / 2; // put the snake back to the center
    game->dirX = 1;
    game->dirY = 0; // start moving right
    game->length = 0;
    game->score = 0;
    game->moveInterval = 0.3f; // reset speed to 0.3s per block
    game->state = STATE_PLAYING;
    game->dirChanged = false; // unlock direction input for a fresh round

    SpawnObstacles(game); // spawn random obstacles (-2) based on map size
    SpawnFood(game);      // spawn the first food (game is already a pointer here, so no & needed)
}

int main(void)
{
    InitWindow(screenWidth, screenHeight, "Snake Game!"); // set game window with game title
    SetTargetFPS(60);                                     // set game running at 60 frames per second

    GameState game;
    game.width = 20;
    game.height = 20; // set the width & height of the game map

    game.map = (int *)malloc(game.width * game.height * sizeof(int)); // allocate memory for the game map

    int cellSize = 35;
    int offsetX = (screenWidth - game.width * cellSize) / 2;
    int offsetY = (screenHeight - game.height * cellSize) / 2; // calculate the offset to center the game map in the window

    float moveTimer = 0.0f;
    int selectedSize = 20;            // map size chosen on the title screen (min 5, max 25)
    srand((unsigned int)time(NULL));  // initialize random seed before calling ResetGame (which spawns food)
    game.highScore = LoadHighScore(); // load the saved high score once when the game starts
    ResetGame(&game);                 // initialize all game values and spawn the first food
    game.state = STATE_TITLE;         // start on the title screen

    while (!WindowShouldClose())
    {
        switch (game.state)
        {
        case STATE_TITLE:
            if ((IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) && selectedSize < 25)
            {
                selectedSize++; // increase map size (max 25)
            }
            if ((IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) && selectedSize > 5)
            {
                selectedSize--; // decrease map size (min 5)
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
            {
                game.width = selectedSize;
                game.height = selectedSize;

                free(game.map); // free the old map before allocating the new size
                game.map = (int *)malloc(game.width * game.height * sizeof(int));

                cellSize = 700 / game.width; // auto-scale cell size to fit the 1000x800 window
                offsetX = (screenWidth - game.width * cellSize) / 2;
                offsetY = (screenHeight - game.height * cellSize) / 2;

                ResetGame(&game);
                moveTimer = 0.0f;
            }
            break;

        case STATE_PLAYING:
            if (IsKeyPressed(KEY_P))
            {
                game.state = STATE_PAUSED;
                break;
            }

            if (!game.dirChanged) // only allow one turn per move step to prevent quick double-key self-collision
            {
                if (IsKeyPressed(KEY_W) && game.dirY != 1)
                {
                    game.dirX = 0;
                    game.dirY = -1;
                    game.dirChanged = true;
                }
                else if (IsKeyPressed(KEY_S) && game.dirY != -1)
                {
                    game.dirX = 0;
                    game.dirY = 1;
                    game.dirChanged = true;
                }
                else if (IsKeyPressed(KEY_A) && game.dirX != 1)
                {
                    game.dirX = -1;
                    game.dirY = 0;
                    game.dirChanged = true;
                }
                else if (IsKeyPressed(KEY_D) && game.dirX != -1)
                {
                    game.dirX = 1;
                    game.dirY = 0;
                    game.dirChanged = true;
                }
            }

            moveTimer += GetFrameTime();        // increment the move timer by the time elapsed since the last frame
            if (moveTimer >= game.moveInterval) // if the timer has reached the move interval, update the snake's position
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
                game.dirChanged = false; // unlock direction input for the next step

                if (game.headX < 0 || game.headX >= game.width || game.headY < 0 || game.headY >= game.height)
                {
                    game.state = STATE_GAMEOVER; // end the game when the snake hits the wall
                }
                else if (game.map[game.headY * game.width + game.headX] > 0 || game.map[game.headY * game.width + game.headX] == -2)
                {
                    game.state = STATE_GAMEOVER; // end the game when hitting own body or an obstacle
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
                    game.score += 10;                // add 10 points for eating food
                    if (game.score > game.highScore) // update and save high score when beaten
                    {
                        game.highScore = game.score;
                        SaveHighScore(game.highScore);
                    }
                    if (game.moveInterval > 0.08f) // cap the max speed at 0.08s so it stays playable
                    {
                        game.moveInterval -= 0.01f; // make the snake move slightly faster
                    }
                    game.map[game.headY * game.width + game.headX] = 0; // mark the food cell as empty (0) after the snake eats it
                    if (!SpawnFood(&game))                              // if no empty cell is left, the player wins
                    {
                        game.state = STATE_WIN;
                    } // spawn a new food after the snake consumes the previous one
                }
            }
            break;

        case STATE_PAUSED:
            if (IsKeyPressed(KEY_P))
            {
                game.state = STATE_PLAYING;
            }
            break;

        case STATE_GAMEOVER:
        case STATE_WIN:
            if (IsKeyPressed(KEY_R)) // restart with the same map size
            {
                ResetGame(&game);
                moveTimer = 0.0f;
            }
            else if (IsKeyPressed(KEY_M)) // go back to title screen to change map size
            {
                game.state = STATE_TITLE;
            }
            break;
        }

        BeginDrawing(); // start drawing on the window

        ClearBackground(RAYWHITE); // clear window's background color to white

        DrawText(TextFormat("Score: %d", game.score), offsetX, 10, 30, DARKGRAY);                // show current score above the grid
        DrawText(TextFormat("High Score: %d", game.highScore), offsetX + 450, 10, 30, DARKGRAY); // show high score above the grid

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
                else if (game.map[y * game.width + x] == -2) // if the cell contains an obstacle, draw a gray rectangle
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, GRAY);
                }
                DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, DARKGRAY);
                // draw the grid lines for the game map
            }
        }

        DrawRectangle(offsetX + game.headX * cellSize, offsetY + game.headY * cellSize, cellSize, cellSize, YELLOW);
        // draw the snake's head on the game map and make it yellow

        if (game.state == STATE_TITLE)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(RAYWHITE, 0.9f));
            DrawText("SNAKE GAME", 320, 250, 55, DARKGREEN);
            DrawText(TextFormat("Map Size: %d x %d  (W/S or Up/Down)", selectedSize, selectedSize), 240, 345, 28, DARKGRAY);
            DrawText("Press ENTER or SPACE to Start", 270, 415, 30, BLACK);
            DrawText("WASD: Move  |  P: Pause", 345, 475, 24, GRAY);
        }
        else if (game.state == STATE_PAUSED)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(RAYWHITE, 0.75f));
            DrawText("PAUSED", 400, 350, 50, DARKGRAY);
            DrawText("Press P to Resume", 360, 415, 30, GRAY);
        }
        else if (game.state == STATE_GAMEOVER)
        {
            DrawText("GAME OVER!", 350, 340, 50, RED);
            DrawText("Press R to Restart  |  M for Menu", 265, 410, 28, DARKGRAY);
        }
        else if (game.state == STATE_WIN)
        {
            DrawText("YOU WIN!", 380, 340, 50, DARKGREEN);
            DrawText("Press R to Restart  |  M for Menu", 265, 410, 28, DARKGRAY);
        }

        EndDrawing(); // end drawing on the window
    }

    free(game.map);
    game.map = NULL; // free memory allocated for the map and set pointer to NULL avoiding dangling pointer

    CloseWindow(); // close window
    return 0;
}
