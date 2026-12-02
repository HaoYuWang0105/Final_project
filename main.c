#include "raylib.h"

#define screenWidth 1000 
#define screenHeight 800   //set the width&height of game window

int main(void){
    InitWindow(screenWidth, screenHeight, "Snake Game!\n"); //set game window with game title
    SetTargetFPS(60);  //set game running at 60 frames per second 

    while(!WindowShouldClose()){  //Detect window close button or ESC key
        /*  Update
        *----------------------------------------------------------------------------------
        * TODO: Update your variables here
        *----------------------------------------------------------------------------------
        *Draw
        *----------------------------------------------------------------------------------*/
        BeginDrawing();

            ClearBackground(RAYWHITE);

            DrawText("Congrats ! You created your first window 676767 !", 190, 200, 25, BLACK);

        EndDrawing();


    }

}




