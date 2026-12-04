#include "raylib.h"
#include <stdlib.h>

#define screenWidth 1000
#define screenHeight 800 // set the width&height of game window

typedef struct
{
    int width;
    int height;
    int *map;
} GameState; // define a struct to hold the game state

int main(void)
{
    InitWindow(screenWidth, screenHeight, "Snake Game!"); // set game window with game title
    SetTargetFPS(60);                                     // set game running at 60 frames per second

    GameState game;

    game.width = 20;
    game.height = 20;                                                 // set the width&height of the game map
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

    while (!WindowShouldClose())
    { // Detect window close button or ESC key
        /*  Update
         *----------------------------------------------------------------------------------
         * TODO: Update your variables here
         *----------------------------------------------------------------------------------
         *Draw
         *----------------------------------------------------------------------------------*/
        BeginDrawing(); // start drawing on the window
         
        ClearBackground(RAYWHITE); // clear window's background color to white

        // DrawText("Congrats ! You created your first window 676767 !", 190, 200, 25, BLACK);
        //  print out text off the initial window
        for (int x = 0; x < game.width; x++)
        {
            for (int y = 0; y < game.height; y++)
            {
                DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, DARKGRAY);
                // draw the grid lines for the game map
            }
        }

        EndDrawing(); // end drawing on the window
    }
    free(game.map);
    game.map = NULL; // free memory allocated for the map and set pointer to NULL avoiding gangling pointer

    CloseWindow(); // close window
    return 0;
}
