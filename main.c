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
    int dirX;              // define the direction of the snake's movement to the right (1) or left (-1)
    int dirY;              // define the direction of the snake's movement to the down (1) or up (-1)
    int length;            // define the length of the snake's body
    int score;             // track the player's current score
    int highScore;         // track the player's highest score achieved during the game
    int lives;             // player's remaining lives (starts at 1, max 3)
    float moveInterval;    // time in seconds between each move (gets smaller as the snake speeds up)
    float speedBoostTimer; // remaining time in seconds for Speed Booster (0 = inactive)
    GameScreen state;      // track current screen (title, playing, paused, gameover, win)
    bool dirChanged;       // lock direction input until the snake actually moves one step
} GameState;               // define a struct to hold the game state and snake's (X,Y) position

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

void SpawnBooster(GameState *game) // spawn one random booster (-3, -4, or -5) if none is on the map
{
    bool hasEmpty = false;
    for (int y = 0; y < game->height; y++)
    {
        for (int x = 0; x < game->width; x++)
        {
            int cell = game->map[y * game->width + x];
            if (cell <= -3) // a booster already exists on the map
            {
                return;
            }
            if (!(x == game->headX && y == game->headY) && cell == 0)
            {
                hasEmpty = true;
            }
        }
    }

    if (!hasEmpty)
        return;

    int x, y;
    do
    {
        x = rand() % game->width;
        y = rand() % game->height;
    } while ((x == game->headX && y == game->headY) || game->map[y * game->width + x] != 0);

    // -3: Speed Booster, -4: Size Reducer, -5: Extra Life
    game->map[y * game->width + x] = -3 - (rand() % 3);
}

void HandleCollision(GameState *game) // use an extra life if available, otherwise Game Over
{
    if (game->lives > 1)
    {
        game->lives--;
        for (int i = 0; i < game->width * game->height; i++)
        {
            if (game->map[i] > 0)
            {
                game->map[i] = 0; // clear old body marks so the snake doesn't get trapped
            }
        }
        game->headX = game->width / 2;
        game->headY = game->height / 2; // respawn safely at the center (guaranteed obstacle-free)
        game->dirX = 1;
        game->dirY = 0;
        game->dirChanged = false;

        int centerIdx = game->headY * game->width + game->headX;
        if (game->map[centerIdx] == -1) // if food happened to be at the center, relocate it
        {
            game->map[centerIdx] = 0;
            SpawnFood(game);
        }
        else if (game->map[centerIdx] <= -3)
        {
            game->map[centerIdx] = 0;
        }
    }
    else
    {
        game->state = STATE_GAMEOVER;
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
    game->dirChanged = false;     // unlock direction input for a fresh round
    game->lives = 1;              // set initial live to 1 (max 3)
    game->speedBoostTimer = 0.0f; // initialize speed boost timer

    SpawnObstacles(game); // spawn random obstacles (-2) based on map size
    SpawnFood(game);      // spawn the first food (game is already a pointer here, so no & needed)
}

int main(void)
{
    InitWindow(screenWidth, screenHeight, "Snake Game!"); // set game window with game title
    SetTargetFPS(60);                                     // set game running at 60 frames per second
    Texture2D headTex = LoadTexture("head.png");//load custom image for the snake's head (optional, fallback to yellow square if missing)
    GameState game;
    game.width = 25;
    game.height = 25; // set the width & height of the game map

    game.map = (int *)malloc(game.width * game.height * sizeof(int)); // allocate memory for the game map

    int cellSize = 30; // set the size of each cell in the game map (in pixels)
    int offsetX = (screenWidth - game.width * cellSize) / 2;
    int offsetY = (screenHeight - game.height * cellSize) / 2; // calculate the offset to center the game map in the window

    float moveTimer = 0.0f;
    float boosterTimer = 0.0f;        // timer to periodically spawn boosters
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
                boosterTimer = 0.0f;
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

            // update speed boost countdown
            if (game.speedBoostTimer > 0.0f)
            {
                game.speedBoostTimer -= GetFrameTime();
                if (game.speedBoostTimer < 0.0f)
                    game.speedBoostTimer = 0.0f;
            }

            // spawn a random booster every 6 seconds
            boosterTimer += GetFrameTime();
            if (boosterTimer >= 6.0f)
            {
                SpawnBooster(&game);
                boosterTimer = 0.0f;
            }

            float currentInterval = (game.speedBoostTimer > 0.0f) ? (game.moveInterval * 0.5f) : game.moveInterval;
            moveTimer += GetFrameTime();
            if (moveTimer >= currentInterval)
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
                    game.map[game.headY * game.width + game.headX] = game.length;
                }

                game.headX += game.dirX;
                game.headY += game.dirY;
                moveTimer = 0.0f;
                game.dirChanged = false;

                if (game.headX < 0 || game.headX >= game.width || game.headY < 0 || game.headY >= game.height)
                {
                    HandleCollision(&game); // wall collision
                }
                else
                {
                    int cell = game.map[game.headY * game.width + game.headX];
                    if (cell > 0 || cell == -2)
                    {
                        HandleCollision(&game); // self or obstacle collision
                    }
                    else if (cell == -1) // normal food
                    {
                        game.length++;
                        for (int i = 0; i < game.width * game.height; i++)
                        {
                            if (game.map[i] > 0)
                                game.map[i]++;
                        }
                        game.score += (game.speedBoostTimer > 0.0f) ? 20 : 10; // double points during speed boost
                        if (game.score > game.highScore)
                        {
                            game.highScore = game.score;
                            SaveHighScore(game.highScore);
                        }
                        if (game.moveInterval > 0.08f)
                        {
                            game.moveInterval -= 0.005f; // gentler gradual speed-up per food
                        }
                        game.map[game.headY * game.width + game.headX] = 0;
                        if (!SpawnFood(&game))
                        {
                            game.state = STATE_WIN;
                        }
                    }
                    else if (cell == -3) // Speed Booster: 5s of 2x speed and 2x score
                    {
                        game.speedBoostTimer = 5.0f;
                        game.map[game.headY * game.width + game.headX] = 0;
                    }
                    else if (cell == -4) // Size Reducer: shrink body by 2 segments
                    {
                        int shrink = (game.length < 2) ? game.length : 2;
                        game.length -= shrink;
                        for (int i = 0; i < game.width * game.height; i++)
                        {
                            if (game.map[i] > 0)
                            {
                                game.map[i] -= shrink;
                                if (game.map[i] < 0)
                                    game.map[i] = 0;
                            }
                        }
                        game.map[game.headY * game.width + game.headX] = 0;
                    }
                    else if (cell == -5) // Extra Life: gain 1 extra life (max 3)
                    {
                        if (game.lives < 3)
                            game.lives++;
                        game.map[game.headY * game.width + game.headX] = 0;
                    }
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
                boosterTimer = 0.0f;
            }
            else if (IsKeyPressed(KEY_M)) // go back to title screen to change map size
            {
                game.state = STATE_TITLE;
            }
            break;
        }

        BeginDrawing(); // start drawing on the window

        ClearBackground(RAYWHITE); // clear window's background color to white

        DrawText(TextFormat("Score: %d", game.score), offsetX, 10, 30, DARKGRAY);
        DrawText(TextFormat("Lives: %d", game.lives), offsetX + 240, 10, 30, RED);
        DrawText(TextFormat("High Score: %d", game.highScore), offsetX + 450, 10, 30, DARKGRAY);// display the current score, lives, and high score at the top of the window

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
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, YELLOW);
                }
                else if (game.map[y * game.width + x] == -2) // if the cell contains an obstacle, draw a gray rectangle
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, GRAY);
                }
                else if (game.map[y * game.width + x] == -3) // Speed Booster
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, SKYBLUE);
                }
                else if (game.map[y * game.width + x] == -4) // Size Reducer
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, PURPLE);
                }
                else if (game.map[y * game.width + x] == -5) // Extra Life
                {
                    DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, PINK);
                }
                DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, DARKGRAY);
                // draw the grid lines for the game map
            }
        }

        if (headTex.id > 0) // draw custom image if loaded successfully
        {
            float rotation = 0.0f; // default: facing up (0 degrees)
            if (game.dirX == 1)       rotation = 90.0f;  // facing right
            else if (game.dirY == 1)  rotation = 180.0f; // facing down
            else if (game.dirX == -1) rotation = 270.0f; // facing left

            Rectangle src = { 0, 0, (float)headTex.width, (float)headTex.height };
            Rectangle dest = {
                (float)(offsetX + game.headX * cellSize) + cellSize / 2.0f,
                (float)(offsetY + game.headY * cellSize) + cellSize / 2.0f,
                (float)cellSize,
                (float)cellSize
            };
            Vector2 origin = { cellSize / 2.0f, cellSize / 2.0f }; // pivot at the center of the cell
            DrawTexturePro(headTex, src, dest, origin, rotation, WHITE); // WHITE keeps original colors
        }
        else // fallback to yellow square if the image file is missing
        {
            DrawRectangle(offsetX + game.headX * cellSize, offsetY + game.headY * cellSize, cellSize, cellSize, YELLOW);
        }

        if (game.speedBoostTimer > 0.0f)
        {
            DrawText(TextFormat("SPEED BOOST: %.1fs (2x SCORE!)", game.speedBoostTimer), offsetX + 130, screenHeight - 38, 26, BLUE);
        }
        else
        {
            DrawText("Boosters:  [Blue] Speed (2x)   [Purple] Shrink   [Pink] +1 Life", offsetX + 10, screenHeight - 35, 21, DARKGRAY);
        }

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
    UnloadTexture(headTex); // free GPU texture memory before closing the window
    CloseWindow(); // close window
    return 0;
}
