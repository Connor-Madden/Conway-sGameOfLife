//Required Console Arguments: <number of rows> <number of columns> <random seed value> <number of generations to run for>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include "raylib.h"
#include <time.h>

// DO NOT USE FOR PERFORMANCE COMPARISON
// This implementation works in serial to calculate and draw each generation
// Drawing and simulation is slowed down so you can see what is going on
// Used to show what is actually happening in simulation

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 800

#define HEADER_HEIGHT 60
#define GRID_HEIGHT (WINDOW_HEIGHT - HEADER_HEIGHT)

#define UPDATE_INTERVAL 0.15f

typedef struct {
    int rows;
    int columns;
    int seed;
    int** gameboard;
    int** nextgameboard;
} Gameboard;


// Check whether all cells are dead
bool allZero(Gameboard board) {

    for (int i = 0; i < board.rows; i++) {
        for (int j = 0; j < board.columns; j++) {

            if (board.gameboard[i][j] != 0) {
                return false;
            }
        }
    }

    return true;
}


// Generate the initial gameboard
bool generate(Gameboard* board, int rows, int columns, int seed) {

    board->rows = rows;
    board->columns = columns;
    board->seed = seed;

    board->gameboard = calloc(rows, sizeof(int*));
    board->nextgameboard = calloc(rows, sizeof(int*));

    if (board->gameboard == NULL || board->nextgameboard == NULL) {
        return false;
    }

    for (int i = 0; i < rows; i++) {

        board->gameboard[i] = malloc(columns * sizeof(int));
        board->nextgameboard[i] = calloc(columns, sizeof(int));

        if (board->gameboard[i] == NULL ||
            board->nextgameboard[i] == NULL) {
            return false;
        }
    }

    srand(seed);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board->gameboard[i][j] = rand() % 2;
        }
    }

    return true;
}


// Free allocated memory
void freeGameboard(Gameboard* board) {

    if (board->gameboard != NULL) {
        for (int i = 0; i < board->rows; i++) {
            free(board->gameboard[i]);
        }
        free(board->gameboard);
    }

    if (board->nextgameboard != NULL) {
        for (int i = 0; i < board->rows; i++) {
            free(board->nextgameboard[i]);
        }
        free(board->nextgameboard);
    }
}


// Calculate the next generation
void step(Gameboard* board) {

    int rowOffsets[] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int colOffsets[] = {-1, 0, 1, -1, 1, -1, 0, 1};

    for (int i = 0; i < board->rows; i++) {

        for (int j = 0; j < board->columns; j++) {

            int neighbours = 0;

            for (int k = 0; k < 8; k++) {

                int neighbourRow = i + rowOffsets[k];
                int neighbourCol = j + colOffsets[k];

                if (neighbourRow >= 0 &&
                    neighbourRow < board->rows &&
                    neighbourCol >= 0 &&
                    neighbourCol < board->columns) {

                    if (board->gameboard[neighbourRow][neighbourCol] == 1) {
                        neighbours++;
                    }
                }
            }

            if (board->gameboard[i][j] == 0 && neighbours == 3) {
                board->nextgameboard[i][j] = 1;
            }
            else if (board->gameboard[i][j] == 1 &&
                     (neighbours == 2 || neighbours == 3)) {
                board->nextgameboard[i][j] = 1;
            }
            else {
                board->nextgameboard[i][j] = 0;
            }
        }
    }

    // Swap the boards
    int** temp = board->gameboard;
    board->gameboard = board->nextgameboard;
    board->nextgameboard = temp;
}


// Draw the header separately from the gameboard
void drawHeader(int generations, int runtime, bool finished) {

    DrawRectangle(0, 0, WINDOW_WIDTH, HEADER_HEIGHT, BLACK);

    DrawText(
        TextFormat("Generation: %d / %d", generations, runtime),
        10, 10, 20, GREEN
    );

    if (finished) {
        DrawText("Simulation finished", 10, 35, 18, YELLOW);
    }
}


// Draw the gameboard underneath the header
void drawGameboard(Gameboard board) {

    float cellWidth = (float)WINDOW_WIDTH / board.columns;
    float cellHeight = (float)GRID_HEIGHT / board.rows;

    for (int i = 0; i < board.rows; i++) {

        for (int j = 0; j < board.columns; j++) {

            int x = (int)(j * cellWidth);
            int y = HEADER_HEIGHT + (int)(i * cellHeight);

            int width = (int)((j + 1) * cellWidth) - x;
            int height = (int)((i + 1) * cellHeight)
                         - (int)(i * cellHeight);

            // Leave a small gap between cells for grid lines
            if (width > 1) width--;
            if (height > 1) height--;

            // White = alive, dark gray = dead
            Color cellColor = board.gameboard[i][j] == 1
                ? RAYWHITE
                : DARKGRAY;

            DrawRectangle(x, y, width, height, cellColor);
        }
    }
}


int main(int argc, char* argv[]) {

    if (argc != 5) {
        printf("Usage: %s <rows> <columns> <seed> <runtime>\n", argv[0]);
        return 1;
    }

    int rows = atoi(argv[1]);
    int cols = atoi(argv[2]);
    int seed = atoi(argv[3]);
    int runtime = atoi(argv[4]);

    if (rows <= 0 || cols <= 0 || runtime < 0) {
        printf("Invalid arguments.\n");
        return 1;
    }

    Gameboard gameboard = {0};

    if (!generate(&gameboard, rows, cols, seed)) {
        printf("Failed to allocate gameboard memory.\n");
        freeGameboard(&gameboard);
        return 1;
    }

    // Initialize Raylib
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Conway's Game of Life");
    SetTargetFPS(60);

    int generations = 0;
    float accumulator = 0.0f;
    
    bool started = false;
    bool finished = (runtime == 0 || allZero(gameboard));

    clock_t start;

    // Main rendering loop
    while (!WindowShouldClose()) {

        float deltaTime = GetFrameTime();
        if(!started && IsKeyPressed(KEY_SPACE))
        {
          started = true;
          start = clock();
        }

        if (started && !finished) {

            accumulator += deltaTime;

            // Advance simulation at fixed intervals
            while (accumulator >= UPDATE_INTERVAL) {

                step(&gameboard);
                generations++;

                accumulator -= UPDATE_INTERVAL;

                if (generations >= runtime || allZero(gameboard)) {
                    finished = true;
                    break;
                }
            }
        }

        BeginDrawing();

        ClearBackground(BLACK);

        // Draw the header separately
        drawHeader(generations, runtime, finished);

        // Draw the current generation underneath the header
        drawGameboard(gameboard);

        EndDrawing();
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;

    printf("Generations: %d\n", generations);
    printf("Total simulation time: %.6f seconds\n", elapsed);

    // Clean up
    CloseWindow();
    freeGameboard(&gameboard);

    return 0;
}
